"""Usage: CORPUS NEW_RENDER BASELINE04_RENDER REAL_ROOM OUTPUT
Independent DYNAMICS regression, input/rate checks, stale-model failures and physical room.
No subjective acceptance. All file I/O / resampling is offline.
"""
import sys,pathlib,subprocess,json,hashlib
import numpy as np,soundfile as sf,pyloudnorm as pyln
from scipy.signal import resample_poly
corpus,new,old,room,out=[pathlib.Path(p).resolve() for p in sys.argv[1:6]];out.mkdir(parents=True,exist_ok=True)
rows=[];exports=[];sources=[]
def run(x,sr,exe,label,ctrl=(0,0,0),profile='factory',dr=0,mode='both'):
 a=out/'in.f32';b=out/'out.f32';m=out/(label+'.json');x.astype('<f4').tofile(a)
 args=[str(exe),str(a),str(b),str(sr),*map(str,ctrl),str(profile),str(m),str(dr)]
 if exe==new:args.append(mode)
 subprocess.run(args,check=True,stdout=subprocess.DEVNULL)
 y=np.fromfile(b,'<f4').astype(float);assert y.shape==x.shape and np.isfinite(y).all()
 return y,json.loads(m.read_text()),str(m)+'.profile'
def export(label,variants,sr):
 folder=out/'audio'/label;folder.mkdir(parents=True,exist_ok=True);meter=pyln.Meter(sr);target=float(meter.integrated_loudness(next(iter(variants.values()))));g={k:0 if 'REMOVED' in k else target-float(meter.integrated_loudness(v)) for k,v in variants.items()};head=min(0.,-1.-20*np.log10(max(1e-20,max(np.max(abs(v))*10**(g[k]/20) for k,v in variants.items()))))
 for name,y in variants.items():
  p=folder/(name+'.wav');sf.write(p,y*10**((g[name]+head)/20),sr,subtype='PCM_24');z,rate=sf.read(p);assert rate==sr and max(abs(z))<1
  exports.append({'file':p.relative_to(out).as_posix(),'match_db':g[name],'shared_headroom_db':head,'lufs':float(meter.integrated_loudness(z)) if np.max(abs(z)) else None,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()})
def resample(x,fromrate,to):
 d=np.gcd(fromrate,to);return resample_poly(x,to//d,fromrate//d)
def err(y,ref):return float(10*np.log10(max(1e-30,np.mean((y-ref)**2))/max(1e-30,np.mean(ref**2))))
for speaker in ['6930','1320','260','5639']:
 paths=sorted((corpus/speaker).glob('**/*.flac'))[:6];original=np.concatenate([sf.read(p)[0] for p in paths]);sources.extend({'file':p.relative_to(corpus).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'license':'CC BY4.0','source':'https://openslr.org/12'} for p in paths)
 sr=48000;x=resample(original,16000,sr)
 for level in [0,-12,-24]:
  inp=x*10**(level/20);_,nl,npf=run(inp,sr,new,speaker+f'-new-learn-{level}',profile='learn');_,ol,opf=run(inp,sr,old,speaker+f'-old-learn-{level}',profile='learn')
  # The first34 calibrated fields differ only in de-esser fields; explicitly assert learned DYNAMICS fields.
  dynkeys=[k for k in nl['calibration'] if k.startswith(('comp','makeup','activity','noise','floor'))]
  assert all(nl['calibration'][k]==ol['calibration'][k] for k in dynkeys),(speaker,level,'calibration changed')
  for amount in [0,25,50,75,100]:
   y,_,_=run(inp,sr,new,speaker+f'-new-D{amount}-{level}',(0,0,amount),npf);z,_,_=run(inp,sr,old,speaker+f'-old-D{amount}-{level}',(0,0,amount),opf);same=bool(np.array_equal(y,z));assert same,(speaker,level,amount)
   meter=pyln.Meter(sr);rows.append({'test':'real-voice-dynamics-regression','speaker':speaker,'input_level_db':level,'dynamics':amount,'byte_identical_float32':same,'calibration_fields_unchanged':dynkeys,'lufs':float(meter.integrated_loudness(y)),'sample_peak_dbfs':float(20*np.log10(max(abs(y))))})
  if level==0:
   ny,_,_=run(inp,sr,new,speaker+'-full-new',(25,50,40),npf);oy,_,_=run(inp,sr,old,speaker+'-full-old',(25,50,40),opf)
   export(speaker+'-fullchain',{'V04-C25-E50-D40-DR0':oy[27*sr:35*sr],'V05-C25-E50-D40-DR0':ny[27*sr:35*sr],'REMOVED-OLD-MINUS-NEW-RAW':(oy-ny)[27*sr:35*sr]},sr)
 # Different rates, independently learned input levels. Real speech held out after25s.
 for sr in [44100,96000]:
  dry=resample(original,16000,sr)*10**(-12/20);lag=round(.031*sr);wet=dry.copy();wet[lag:]+=.5*dry[:-lag]
  _,learn,pf=run(wet,sr,new,speaker+f'-rate{sr}-learn',profile='learn');ref,_,_=run(dry[25*sr:35*sr],sr,new,speaker+f'-rate{sr}-ref',profile=pf)
  for amount in [0,25,50,75,100]:
   y,_,_=run(wet[25*sr:35*sr],sr,new,speaker+f'-rate{sr}-DR{amount}',profile=pf,dr=amount);rows.append({'test':'echo-sample-rate-input-level','speaker':speaker,'sample_rate':sr,'input_attenuation_db':-12,'amount':amount,'echo_ms':learn['calibration']['echoMs'],'coefficient':learn['calibration']['echoGain'],'confidence':learn['calibration']['echoConfidence'],'heldout_error_db':err(y[2*sr:],ref[2*sr:])})
 # Deliberately wrong/current room changed after LEARN. Do not count as benefit.
 if speaker=='6930':
  sr=48000;dry=resample(original,16000,sr);lag=round(.031*sr);wet=dry.copy();wet[lag:]+=.5*dry[:-lag];_,learn,pf=run(wet,sr,new,'mismatch-learn',profile='learn')
  truth,_,_=run(dry[25*sr:35*sr],sr,new,'mismatch-ref',profile=pf)
  for label,delay,gain in [('dry-after-learn',31,0),('delay-moved-0.2ms',31.2,.5),('delay-changed-65ms',65,.5),('coefficient-changed',31,.2)]:
   l=round(delay*.001*sr);changed=dry.copy();changed[l:]+=gain*dry[:-l];inp=changed[25*sr:35*sr];variants={}
   for amount in [0,25,50,75,100]:
    y,_,_=run(inp,sr,new,'mismatch-'+label+str(amount),profile=pf,dr=amount);variants[f'DE-REVERB-{amount}']=y[2*sr:];rows.append({'test':'stale-room-model-failure','label':label,'amount':amount,'heldout_error_db':err(y[2*sr:],truth[2*sr:]),'warning':'Fixed qualified model learned on a different room; re-learn or use0%. Can add coloration/echo.'})
   variants['KNOWN-DRY']=truth[2*sr:];variants['REMOVED-RAW']=variants['DE-REVERB-0']-variants['DE-REVERB-100'];export(label,variants,sr)
 print('PASS extra',speaker,flush=True)
# Physical replay recordings: one real room, four speakers, not four rooms or live human mic tests.
manifest=json.loads((room/'sources.json').read_text());clips=[]
for source in manifest:
 p=room/source['local'];assert hashlib.sha256(p.read_bytes()).hexdigest()==source['sha256'];x,rate=sf.read(p);clips.append(resample(x,rate,48000));sources.append(source)
sr=48000;x=np.concatenate(clips);assert len(x)>sr*30
_,learn,pf=run(x,sr,new,'physical-room-learn',profile='learn');_,ol,opf=run(x,sr,old,'physical-room-oldlearn',profile='learn');inp=x[25*sr:];tracks={}
for amount in [0,25,50,75,100]:
 y,m,_=run(inp,sr,new,'physical-room-'+str(amount),profile=pf,dr=amount);tracks[f'V05-DE-REVERB-{amount}']=y[2*sr:10*sr];rows.append({'test':'physical-room-no-dry-reference','amount':amount,'calibration':learn['calibration'],'training_seconds':25,'heldout_start_seconds':27,'lufs':float(pyln.Meter(sr).integrated_loudness(y)),'sample_peak_dbfs':float(20*np.log10(max(abs(y)))),'note':'No corresponding dry reference; no hall-removal or speech-transparency verdict.'})
y,_,_=run(inp,sr,old,'physical-room-old100',profile=opf,dr=100);tracks['V04-DE-REVERB-100']=y[2*sr:10*sr];tracks['REMOVED-RAW']=tracks['V05-DE-REVERB-0']-tracks['V05-DE-REVERB-100'];export('physical-room-heldout',tracks,sr)
(out/'results.json').write_text(json.dumps({'version':'0.5.0','human_listening':False,'cases':rows,'exports':exports,'source_attribution':sources},indent=2)+'\n')
for name in ['in.f32','out.f32']:(out/name).unlink(missing_ok=True)
