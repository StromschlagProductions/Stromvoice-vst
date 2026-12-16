"""Usage: CORPUS NEW_RENDER BASELINE04_RENDER OUTPUT
Actual audio energy curves on noisy real speech; boundaries are signal-derived, not manual word labels.
"""
import sys,pathlib,subprocess,json,hashlib
import numpy as np,soundfile as sf,pyloudnorm as pyln
from scipy.signal import resample_poly,butter,sosfilt
corpus,new,old,out=[pathlib.Path(p).resolve() for p in sys.argv[1:5]];out.mkdir(parents=True,exist_ok=True);sr=48000;rows=[];exports=[];sources=[]
def run(x,exe,label,amount=0,profile='learn'):
 a=out/'in.f32';b=out/'out.f32';m=out/(label+'.json');x.astype('<f4').tofile(a);subprocess.run([str(exe),str(a),str(b),str(sr),str(amount),'0','0',str(profile),str(m)],check=True,stdout=subprocess.DEVNULL);y=np.fromfile(b,'<f4').astype(float);return y,json.loads(m.read_text()),str(m)+'.profile'
for sp in ['6930','1320','260','5639']:
 paths=sorted((corpus/sp).glob('**/*.flac'))[:6];parts=[];ends=[];tails=[];breaths=[];cursor=0;rng=np.random.default_rng(42)
 sources.extend({'file':p.relative_to(corpus).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'license':'CC BY4.0','source':'https://openslr.org/12'} for p in paths)
 for p in paths:
  v=resample_poly(sf.read(p)[0],3,1);n=960;vf=np.mean(v[:len(v)//n*n].reshape(-1,n)**2,axis=1);end=min(len(v),int((np.flatnonzero(vf>max(vf)*.003)[-1]+1)*n));start=max(0,end-sr//2);v=v.copy();v[start:end]*=np.linspace(1,10**(-12/20),end-start);tails.append([cursor+start,cursor+end]);v=v[:min(len(v),end+sr//20)];parts.append(v);cursor+=len(v)
  b=sosfilt(butter(2,[600,4000],fs=sr,btype='bandpass',output='sos'),rng.normal(size=int(sr*.16)));b*=.001/np.sqrt(np.mean(b*b));b*=np.sin(np.linspace(0,np.pi,len(b)));breaths.append([cursor,cursor+len(b)]);parts.append(b);cursor+=len(b);ends.append(cursor);parts.append(np.zeros(int(sr*1.2)));cursor+=int(sr*1.2)
 dry=np.concatenate(parts);fan=sosfilt(butter(2,650,fs=sr,output='sos'),rng.normal(size=len(dry)));fan*=np.sqrt(np.mean(np.concatenate([sf.read(p)[0] for p in paths])**2))*.035/np.sqrt(np.mean(fan*fan));x=dry+fan+.002*np.sin(2*np.pi*35*np.arange(len(dry))/sr)
 variants={};curves={};reference=None
 for version,exe in [('V04',old),('V05',new)]:
  base,learn,pf=run(x,exe,sp+'-'+version+'-learn');assert learn['learn_status']==2
  if reference is None:reference=base
  for amount in [0,25,50,75,100]:
   y,_,_=run(x,exe,sp+f'-{version}-C{amount}',amount,pf);variants[f'{version}-CLEAN-{amount}']=y;curves[f'{version}-CLEAN-{amount}']=[]
   for i,end in enumerate(ends):
    n=480;a=base[end:end+int(sr*1.1)];z=y[end:end+int(sr*1.1)];length=len(a)//n*n;db=10*np.log10(np.maximum(np.mean(z[:length].reshape(-1,n)**2,axis=1),1e-24)/np.maximum(np.mean(a[:length].reshape(-1,n)**2,axis=1),1e-24));cross={str(d):None if len(np.flatnonzero(db<=-d))==0 else float((np.flatnonzero(db<=-d)[0]+.5)*.01) for d in [3,6,12,20,28]}
    rows.append({'speaker':sp,'version':version,'amount':amount,'pause':i,'pause_start_after_speech_and160ms_breath_proxy_seconds':end/sr,'energy_change_db':db.tolist(),'time_seconds':((np.arange(len(db))+.5)*.01).tolist(),'crossings_seconds':cross})
 # Last quiet ending + breath proxy + established pause, compare same learned versions at all strengths.
 stop=ends[-1]+int(sr*1.1);start=max(0,stop-sr*10);tracks={k:y[start:stop] for k,y in variants.items()};tracks['REMOVED-V05-C100-RAW']=(variants['V05-CLEAN-0']-variants['V05-CLEAN-100'])[start:stop];tracks['INPUT-RAW']=x[start:stop]
 target=pyln.Meter(sr).integrated_loudness(tracks['V05-CLEAN-0']);g={k:0 if 'RAW' in k else target-pyln.Meter(sr).integrated_loudness(y) for k,y in tracks.items()};head=min(0.,-1.-20*np.log10(max(np.max(abs(y))*10**(g[k]/20) for k,y in tracks.items())))
 folder=out/'audio'/sp;folder.mkdir(parents=True,exist_ok=True)
 for name,y in tracks.items():
  p=folder/(name+'.wav');sf.write(p,y*10**((g[name]+head)/20),sr,subtype='PCM_24');z,rate=sf.read(p);assert rate==sr and max(abs(z))<1;exports.append({'file':p.relative_to(out).as_posix(),'match_db':float(g[name]),'common_headroom_db':float(head),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'lufs':float(pyln.Meter(sr).integrated_loudness(z))})
 print('PASS real CLEAN curves',sp,flush=True)
(out/'results.json').write_text(json.dumps({'actual_audio_energy':True,'human_listening':False,'boundary_note':'After truncated signal-derived quiet ending and explicitly synthetic160ms breath proxy; no semantic sentence labels. Noise and35Hz rumble added offline.24known pauses.','sample_rate':sr,'cases':rows,'exports':exports,'source_attribution':sources},indent=2)+'\n')
for name in ['in.f32','out.f32']:(out/name).unlink(missing_ok=True)
