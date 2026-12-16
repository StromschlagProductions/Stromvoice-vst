"""Usage: SELECTED_LIBRITTS BASELINE04_RENDER HIFI_QA_OUTPUT
Add independent old v0.4 runs with the same held-out utterances as feedback_hifi_qa.py.
"""
import sys,pathlib,json,subprocess,hashlib
import numpy as np,soundfile as sf,pyloudnorm as pyln
from scipy.signal import resample_poly,butter,sosfilt
corpus,exe,out=map(lambda p:pathlib.Path(p).resolve(),sys.argv[1:4]);data=json.loads((out/'results.json').read_text());sr=48000;meter=pyln.Meter(sr)
def run(x,label,en,profile):
 a=out/'old-in.f32';b=out/'old-out.f32';m=out/(label+'.json');x.astype('<f4').tofile(a);subprocess.run([str(exe),str(a),str(b),str(sr),'0',str(en),'0',str(profile),str(m),'0'],check=True,stdout=subprocess.DEVNULL);return np.fromfile(b,'<f4').astype(float),json.loads(m.read_text()),str(m)+'.profile'
def band(x,lo,hi):return sosfilt(butter(4,[lo,hi],fs=sr,btype='bandpass',output='sos'),x)
def frame(x):return x[:len(x)//960*960].reshape(-1,960)
for sp in ['6930','1320','260','5639']:
 source=next(x for x in data['cases'] if x['speaker']==sp);paths=corpus/'audio'/sp;x=resample_poly(sf.read(paths/source['held_out_file'])[0],2,1);train=np.concatenate([resample_poly(sf.read(paths/p)[0],2,1) for p in source['training_files']]);train=np.tile(train,int(np.ceil(sr*27/len(train))))[:sr*27];_,learn,pf=run(train,sp+'-v04-learn',0,'learn');base,_,_=run(x,sp+'-v04-base',0,pf)
 hf=np.mean(frame(band(base,4000,11500))**2,axis=1);body=np.mean(frame(band(base,200,11500))**2,axis=1);frac=hf/np.maximum(body,1e-20);active=body>max(body)*.005;sib=active&(frac>max(.1,np.quantile(frac[active],.8)));voiced=active&(frac<np.quantile(frac[active],.4))
 folder=out/'audio'/sp;ref,rate=sf.read(folder/'ENHANCE-0.wav');target=meter.integrated_loudness(ref)
 for en in [25,50,75,100]:
  y,m,_=run(x,sp+f'-v04-{en}',en,pf);hf1=np.mean(frame(band(y,4000,11500))**2,axis=1);data['cases'].append({'speaker':sp,'enhance':en,'mode':'v04-both','sibilant_hf_vs_EN0_db':float(10*np.log10(np.mean(hf1[sib])/np.mean(hf[sib]))),'voiced_broadband_vs_EN0_db':float(10*np.log10(np.mean(frame(y)[voiced]**2)/np.mean(frame(base)[voiced]**2))),'calibration':{k:v for k,v in learn['calibration'].items() if k.startswith('deess')}})
  g=target-meter.integrated_loudness(y);z=y*10**(g/20);assert max(abs(z))<1
  p=folder/f'V04-BOTH-{en}.wav';sf.write(p,z,sr,subtype='PCM_24');z,_=sf.read(p);data['exports'].append({'file':p.relative_to(out).as_posix(),'match_db':float(g),'headroom_db':0,'lufs':float(meter.integrated_loudness(z)),'sha256':hashlib.sha256(p.read_bytes()).hexdigest()})
 print('PASS v0.4 isolated de-esser baseline',sp,flush=True)
(out/'results.json').write_text(json.dumps(data,indent=2)+'\n')
for n in ['old-in.f32','old-out.f32']:(out/n).unlink(missing_ok=True)
