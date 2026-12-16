"""Offline v0.4 whole-chain check. Usage: RENDER OLD_R1_CHAIN CORPUS ROOM_DIR OUTPUT.
No subjective listening verdict. Requires requirements-qa.txt; no plugin runtime dependencies.
"""
import pathlib,sys,subprocess,json,hashlib,time
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
from scipy.signal import fftconvolve,resample_poly
root=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'research/dereverb'))
import material
exe,oldchain,corpus,room,out=map(lambda p:pathlib.Path(p).resolve(),sys.argv[1:6]);out.mkdir(parents=True,exist_ok=True)
sr=48000;meter=pyln.Meter(sr);rows=[];sources=[];exported=[]
def loud(x):
 if len(x)<sr//2:return None
 v=float(meter.integrated_loudness(x));return v if np.isfinite(v) else None
def peak(x):return float(20*np.log10(max(1e-12,np.max(np.abs(x)))))
def run(x,amount,clean,dyn,profile,label,removed=False):
 a=out/'input.f32';b=out/'output.f32';m=out/'metrics.json';x.astype('<f4').tofile(a)
 args=[str(exe),str(a),str(b),str(sr),str(clean),'50',str(dyn),str(profile),str(m),str(amount)]
 if removed:args.append('removed')
 subprocess.run(args,check=True,stdout=subprocess.DEVNULL)
 y=np.fromfile(b,'<f4').astype(float);assert y.shape==x.shape and np.isfinite(y).all()
 metrics=json.loads(m.read_text());row={'label':label,'amount_percent':amount,'clean':clean,'enhance':50,'dynamics':dyn,'whole_clip_lufs':loud(y),'sample_peak_dbfs':peak(y),'gain_reduction':metrics['gain_reduction'],'render_seconds':metrics['render_seconds'],'audio_seconds':metrics['audio_seconds'],'removed_mode':removed}
 rows.append(row);return y,row

def export(label,x,variants,dry=None):
 folder=out/'audio'/label;folder.mkdir(parents=True,exist_ok=True);start=sr;stop=min(len(x),start+sr*8)
 if stop-start<sr//2:start=0;stop=len(x)
 ref=variants[0][start:stop];target=loud(ref);tracks={'00-STROMVOICE-DE-REVERB-0':(ref,0.)}
 for amount,y in variants.items():
  if amount==0:continue
  y=y[start:stop];delta=target-loud(y);tracks[f'{amount:03d}-DE-REVERB-MATCHED']=(y*10**(delta/20),delta)
 tracks['REMOVED-100-RAW']=((variants[0]-variants[100])[start:stop],0.)
 if dry is not None:
  y=dry[start:stop];delta=target-loud(y);tracks['KNOWN-DRY-REFERENCE-MATCHED']=(y*10**(delta/20),delta)
 common=min(0.,-1.-max(peak(y) for y,_ in tracks.values()))
 files=[]
 for name,(y,delta) in tracks.items():
  p=folder/(name+'.wav');sf.write(p,y*10**(common/20),sr,subtype='PCM_24');read,rate=sf.read(p);assert rate==sr and len(read)==len(y)
  files.append({'file':p.relative_to(out).as_posix(),'lufs':loud(read),'peak_dbfs':peak(read),'match_db':delta,'common_headroom_db':common,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()})
 exported.append({'label':label,'start_sample':start,'end_sample':stop,'files':files})

for speaker in ['6930','1320','260','5639']:
 dry,ends,quiet,src=material.stimulus(corpus,speaker,sr);sources+=src
 profile=root/f'research/dereverb/fixtures/{speaker}-calibration-model3.txt'
 for kind in ['dry','office','hall']:
  h,rir=material.impulse(kind,sr);x=fftconvolve(dry,h)[:len(dry)];x=x.astype('<f4').astype(float)
  for clean,dyn,setting in [(25,40,'defaults'),(100,100,'max-clean-dynamics')]:
   variants={}
   for amount in [0,25,50,75,100]:
    y,row=run(x,amount,clean,dyn,profile,f'{speaker}-{kind}-{setting}');variants[amount]=y
    # Compare active speech and pause windows from known dry reference independently.
    frame=sr//50;count=len(dry)//frame
    power=np.mean(dry[:count*frame].reshape(-1,frame)**2,axis=1);active=power>max(power)*.002
    yp=y[:count*frame].reshape(-1,frame)
    row['active_speech_rms_dbfs']=float(10*np.log10(max(1e-24,np.mean(yp[active]**2))))
    row['pause_rms_dbfs']=float(10*np.log10(max(1e-24,np.mean(yp[~active]**2))))
    if amount>0:
     base=variants[0];row['active_speech_change_db']=float(10*np.log10(max(1e-24,np.mean(yp[active]**2))/max(1e-24,np.mean(base[:count*frame].reshape(-1,frame)[active]**2))))
    if kind=='office' and setting=='defaults':
     # Same mono insertion, same profile and warm-up as the delivered R1 chain study.
     old=out/'old.f32';oldremoved=out/'old-removed.f32';oldm=out/'old.json'
     subprocess.run([str(oldchain),str(out/'input.f32'),str(old),str(oldremoved),str(sr),str(clean),'50',str(dyn),str(profile),'protected',str(amount),'256',str(oldm)],check=True)
     previous=np.fromfile(old,'<f4');row['r1_chain_byte_identical']=bool(np.array_equal(previous,y.astype('<f4')))
     row['r1_chain_max_abs_difference']=float(np.max(np.abs(previous-y)))
     assert row['r1_chain_byte_identical'],row
   if kind=='office' and setting=='defaults':
    removed,_=run(x,100,clean,dyn,profile,f'{speaker}-removed-diagnostic',True)
    assert np.max(np.abs(removed-(variants[0]-variants[100])))<1e-6
    dryprocessed,_=run(dry,0,clean,dyn,profile,f'{speaker}-known-dry-reference')
    export(speaker+'-office',x,variants,dryprocessed)
 # Independent lower input level, same frozen calibration, not secretly re-learned.
 for amount in [0,25,50,75,100]:run(dry*10**(-12/20),amount,25,40,profile,speaker+'-input-minus12')

room_sources=json.loads((room/'sources.json').read_text());selected=[];seen=set()
for source in room_sources:
 speaker=source['local'].split('-')[0]
 if speaker in seen:continue
 seen.add(speaker);selected.append(source)
for source in selected:
 p=room/source['local'];assert hashlib.sha256(p.read_bytes()).hexdigest()==source['sha256']
 x,rate=sf.read(p);assert x.ndim==1
 divisor=np.gcd(rate,sr);x=resample_poly(x,sr//divisor,rate//divisor);x=x.astype('<f4').astype(float)
 variants={}
 for amount in [0,25,50,75,100]:
  y,row=run(x,amount,25,40,'factory',p.stem);variants[amount]=y;row['real_room_no_dry_reference']=True
 export('real-room-'+p.stem,x,variants)
 sources.append(source)
report={'version':'0.4.0','renderer_sha256':hashlib.sha256(exe.read_bytes()).hexdigest(),'r1_algorithm_unchanged':True,'human_listening':False,'sample_rate':sr,'cases':rows,'source_attribution':sources,'exports':exported,'limitations':['Offline automated measurements, no manual hearing verdict or live dropout proof.','Known dry speech is close-mic corpus, not anechoic; source bandwidth 8 kHz.','Synthetic RIRs use known direct/reference; real rooms here are four voices from one physical room without corresponding dry reference.','R1 risk: quiet speech and word endings can be attenuated; not guaranteed transparent.']}
(out/'results.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
for name in ['input.f32','output.f32','metrics.json','old.f32','old-removed.f32','old.json']:(out/name).unlink(missing_ok=True)
print('PASS',len(rows),'real-voice renders;',len(exported),'listening sets; original R1 chain exact verified',flush=True)
