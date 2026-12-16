"""v0.5 room comparison. Usage: CORPUS NEW_RENDER BASELINE04_RENDER OUT [SAMPLE_RATE]
Known reference + added RIR; first25s LEARN, scoring/listening only on held-out audio.
No subjective acceptance. Requirements: tools/requirements-qa.txt.
"""
import pathlib,sys,subprocess,json,hashlib
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
from scipy.signal import fftconvolve,resample_poly
root=pathlib.Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'research/dereverb'));import material
corpus,new,old,out=map(lambda p:pathlib.Path(p).resolve(),sys.argv[1:5]);out.mkdir(parents=True,exist_ok=True)
sr=int(sys.argv[5]) if len(sys.argv)>5 else 48000;rows=[];exports=[];sources=[];meter=pyln.Meter(sr)
def loud(x):
 v=float(meter.integrated_loudness(x));return v if np.isfinite(v) else -120.
def run(x,exe,label,amount=0,controls=(0,0,0),profile='factory',mode='both'):
 inp=out/'in.f32';target=out/'out.f32';metrics=out/(label+'.json');x.astype('<f4').tofile(inp)
 args=[str(exe),str(inp),str(target),str(sr),*map(str,controls),str(profile),str(metrics),str(amount)]
 if exe==new:args.append(mode)
 subprocess.run(args,check=True,stdout=subprocess.DEVNULL)
 y=np.fromfile(target,'<f4').astype(float);assert y.shape==x.shape and np.isfinite(y).all()
 return y,json.loads(metrics.read_text()),str(metrics)+'.profile'
def export(label,variants):
 folder=out/'audio'/label;folder.mkdir(parents=True,exist_ok=True);target=loud(variants['00-WET-DE-REVERB-0']);tracks={};adjust={}
 for name,y in variants.items():
  delta=0 if 'REMOVED' in name else target-loud(y);tracks[name]=y*10**(delta/20);adjust[name]=delta
 head=min(0.,-1.-20*np.log10(max(1e-12,max(np.max(np.abs(y)) for y in tracks.values()))));files=[]
 for name,y in tracks.items():
  p=folder/(name+'.wav');sf.write(p,y*10**(head/20),sr,subtype='PCM_24');z,rate=sf.read(p);assert rate==sr and len(z)==len(y) and np.max(np.abs(z))<1
  files.append({'file':p.relative_to(out).as_posix(),'lufs':loud(z),'match_db':adjust[name],'shared_headroom_db':head,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()})
 exports.append({'folder':label,'files':files})
for speaker in ['6930','1320','260','5639']:
 paths=sorted((corpus/speaker).glob('**/*.flac'))[:6];original=np.concatenate([sf.read(p)[0] for p in paths]);div=np.gcd(sr,16000);dry=resample_poly(original,sr//div,16000//div)
 sources.extend({'speaker':speaker,'file':p.relative_to(corpus).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'license':'CC BY4.0','source':'https://www.openslr.org/12/'} for p in paths)
 for kind in ['dry','echo7','echo31','echo65','early','office','hall']:
  if kind.startswith('echo'):
   h=np.zeros(round(sr*int(kind[4:])/1000)+1);h[0]=1;h[-1]=.5;rir={'kind':'single deterministic delayed reflection','milliseconds':int(kind[4:]),'coefficient':.5}
  else:h,rir=material.impulse(kind,sr)
  wet=fftconvolve(dry,h)[:len(dry)];head=min(1.,.8/max(np.max(np.abs(wet)),np.max(np.abs(dry))));wet*=head;known=dry*head
  _,learn,pf=run(wet,new,speaker+'-'+kind+'-learn',profile='learn');_,oldlearn,oldpf=run(wet,old,speaker+'-'+kind+'-oldlearn',profile='learn')
  # The first25s are excluded. The initial2s of the later independent pass warm all filter histories.
  start=sr*25;stop=min(len(wet),start+sr*10);x=wet[start:stop];truth=known[start:stop];sl=slice(sr*2,None)
  baseline,_,_=run(x,new,speaker+'-'+kind+'-base',profile=pf);reference,_,_=run(truth,new,speaker+'-'+kind+'-dryref',profile=pf)
  old100,_,_=run(x,old,speaker+'-'+kind+'-old100',100,profile=oldpf)
  tracks={'00-WET-DE-REVERB-0':baseline[sl],'KNOWN-DRY-REFERENCE':reference[sl],'V04-DE-REVERB-100':old100[sl]}
  def dbpower(a):return float(10*np.log10(max(1e-30,np.mean(a*a))))
  for amount in [0,25,50,75,100]:
   y,metrics,_=run(x,new,speaker+'-'+kind+'-'+str(amount),amount,profile=pf)
   active=reference[sl]**2>np.max(reference[sl]**2)*.0001
   n=sr//50;length=len(y[sl])//n*n;xp=reference[sl][:length].reshape(-1,n);yp=y[sl][:length].reshape(-1,n);mask=np.mean(xp*xp,axis=1)>np.max(np.mean(xp*xp,axis=1))*.001
   delta=10*np.log10(np.maximum(np.mean(yp*yp,axis=1),1e-24)/np.maximum(np.mean(xp*xp,axis=1),1e-24))
   row={'speaker':speaker,'kind':kind,'sample_rate':sr,'amount':amount,'training_seconds':25,'heldout_source_start_seconds':27,'model':{k:learn['calibration'][k] for k in ['echoMs','echoGain','echoConfidence']},'rir':rir,'input_common_scale':head,'before_error_db':dbpower((baseline-reference)[sl])-dbpower(reference[sl]),'after_error_db':dbpower((y-reference)[sl])-dbpower(reference[sl]),'speech_frame_change_p01_db':float(np.quantile(delta[mask],.01)),'speech_frame_change_p99_db':float(np.quantile(delta[mask],.99)),'unmatched_lufs':loud(y[sl]),'unmatched_sample_peak_dbfs':float(20*np.log10(max(1e-20,np.max(abs(y[sl]))))),'gain_reduction':metrics['gain_reduction']}
   rows.append(row)
   if amount>0:tracks[f'V05-DE-REVERB-{amount}']=y[sl]
   if amount==100:
    tracks['REMOVED-FULL-OUTPUT-RAW']=(baseline-y)[sl]
    if kind in ['echo31','echo65']:
     full,_,_=run(x,new,speaker+'-'+kind+'-full-new',amount,(25,50,40),pf)
     fullold,_,_=run(x,old,speaker+'-'+kind+'-full-old',amount,(25,50,40),oldpf)
     tracks['FULL-V05-C25-E50-D40-DR100']=full[sl];tracks['FULL-V04-C25-E50-D40-DR100']=fullold[sl]
  if sr==48000:export(speaker+'-'+kind,tracks)
  print('PASS',speaker,kind,'model',tracks.keys(),{k:learn['calibration'][k] for k in ['echoMs','echoGain','echoConfidence']},flush=True)
(out/'results.json').write_text(json.dumps({'version':'0.5.0','human_listening':False,'sample_rate':sr,'cases':rows,'exports':exports,'source_attribution':sources,'notes':['Close-mic corpus is known reference, not anechoic.','Only synthetic fixed single-reflection cases prove this narrow benefit; early/diffuse/long-room failures are retained.','Learning and scoring audio are disjoint in time.','Unmatched speech loudness/peaks and local frame changes remain separate from offline hearing-match gains.']},indent=2,ensure_ascii=False)+'\n')
for name in ['in.f32','out.f32']:(out/name).unlink(missing_ok=True)
