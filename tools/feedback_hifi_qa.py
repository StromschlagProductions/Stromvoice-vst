import sys,pathlib,json,subprocess
import numpy as np,soundfile as sf,hashlib
import pyloudnorm as pyln
meter=pyln.Meter(48000);exports=[]
from scipy.signal import resample_poly,butter,sosfilt
# Usage: LIBRITTS_SELECTED_ROOT RENDER OUTPUT; use sources.json to reproduce selected files.
r=pathlib.Path(sys.argv[1]).resolve();exe=str(pathlib.Path(sys.argv[2]).resolve());out=pathlib.Path(sys.argv[3]).resolve();out.mkdir(parents=True,exist_ok=True);rows=[];sr=48000
def run(x,sp,amount,mode,profile):
 a=out/'in.f32';b=out/(sp+'-'+mode+str(amount)+'.raw.f32');m=out/(sp+'-'+mode+str(amount)+'.json');x.astype('<f4').tofile(a)
 subprocess.run([exe,str(a),str(b),str(sr),'0',str(amount),'0',profile,str(m),'0',mode],check=True)
 return np.fromfile(b,'<f4').astype(float),json.loads(m.read_text()),str(m)+'.profile'
def filtered(x,low,hi):return sosfilt(butter(4,[low,hi],fs=sr,btype='bandpass',output='sos'),x)
for sp in ['6930','1320','260','5639']:
 paths=sorted((r/'audio'/sp).glob('*.wav'));clips=[resample_poly(sf.read(p)[0],2,1) for p in paths]
 # A distinct original utterance is held out from learning, chosen by original HF content only.
 scores=[np.mean(filtered(x,4000,11500)**2)/np.mean(x*x) for x in clips];selected=int(np.argmax(scores));x=clips[selected];train=np.concatenate([y for i,y in enumerate(clips) if i!=selected]);train=np.tile(train,int(np.ceil(sr*27/len(train))))[:sr*27]
 _,learn,pf=run(train,sp,0,'both','learn');base,_,_=run(x,sp,0,'both',pf)
 n=960;count=len(x)//n;frames=lambda y:y[:count*n].reshape(-1,n)
 hf=np.mean(frames(filtered(base,4000,11500))**2,axis=1);body=np.mean(frames(filtered(base,200,11500))**2,axis=1);frac=hf/np.maximum(body,1e-20);active=body>np.max(body)*.005;sib=active&(frac>max(.1,np.quantile(frac[active],.8)));voiced=active&(frac<np.quantile(frac[active],.4))
 variants={'ENHANCE-0':base}
 for amount in [25,50,75,100]:
  for mode in ['eq','deess','both']:
   y,metrics,_=run(x,sp,amount,mode,pf);h=np.mean(frames(filtered(y,4000,11500))**2,axis=1);high8=np.mean(frames(filtered(y,8100,11500))**2,axis=1)
   row={'speaker':sp,'enhance':amount,'mode':mode,'held_out_file':paths[selected].name,'training_files':[p.name for i,p in enumerate(paths) if i!=selected],'sibilant_frames':int(sum(sib)),'sibilant_hf_vs_EN0_db':float(10*np.log10(np.mean(h[sib])/np.mean(hf[sib]))),'voiced_broadband_vs_EN0_db':float(10*np.log10(np.mean(frames(y)[voiced]**2)/np.mean(frames(base)[voiced]**2))),'calibration':{k:v for k,v in learn['calibration'].items() if k.startswith('deess')}}
   rows.append(row)
   variants[f'{mode.upper()}-{amount}']=y
   if amount==100:print(json.dumps(row),flush=True)
 target=meter.integrated_loudness(base);levels={k:target-meter.integrated_loudness(v) for k,v in variants.items()};levels['REMOVED-DEESS-100']=0;variants['REMOVED-DEESS-100']=variants['EQ-100']-variants['BOTH-100'];head=min(0.,-1.-20*np.log10(max(np.max(np.abs(v))*10**(levels[k]/20) for k,v in variants.items())))
 folder=out/'audio'/sp;folder.mkdir(parents=True,exist_ok=True)
 for name,y in variants.items():
  p=folder/(name+'.wav');sf.write(p,y*10**((levels[name]+head)/20),sr,subtype='PCM_24');z,rate=sf.read(p);assert rate==sr and max(abs(z))<1
  exports.append({'file':p.relative_to(out).as_posix(),'match_db':levels[name],'headroom_db':head,'lufs':float(meter.integrated_loudness(z)),'sha256':hashlib.sha256(p.read_bytes()).hexdigest()})
(out/'results.json').write_text(json.dumps({'bandwidth':'24kHz original recordings with actual 8-12kHz energy, 48kHz processing','human_listening':False,'cases':rows,'exports':exports,'source_manifest':json.loads((r/'sources.json').read_text())},indent=2)+'\n')
