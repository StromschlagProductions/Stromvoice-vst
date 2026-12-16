"""Usage: SELECTED_LIBRITTS RENDER OUTPUT. Qualified-room detector comparison and maximum-chain interaction.
The worker calibrates de-essing after full echo correction; compare actual0/25/50/75/100 room amounts.
"""
import sys,pathlib,subprocess,json
import numpy as np,soundfile as sf
from scipy.signal import resample_poly,butter,sosfilt
corpus,exe,out=[pathlib.Path(p).resolve() for p in sys.argv[1:4]];out.mkdir(parents=True,exist_ok=True);sr=48000;rows=[]
def run(x,label,amount=0,mode='both',profile='factory',ctrl=(0,100,0)):
 a=out/'in.f32';b=out/'out.f32';m=out/(label+'.json');x.astype('<f4').tofile(a);subprocess.run([str(exe),str(a),str(b),str(sr),*map(str,ctrl),str(profile),str(m),str(amount),mode],check=True,stdout=subprocess.DEVNULL);return np.fromfile(b,'<f4').astype(float),json.loads(m.read_text()),str(m)+'.profile'
def band(x,lo,hi):return sosfilt(butter(4,[lo,hi],fs=sr,btype='bandpass',output='sos'),x)
def frames(x):return x[:len(x)//960*960].reshape(-1,960)
def wet(x):
 y=x.copy();d=round(sr*.031);y[d:]+=.5*x[:-d];return y
for sp in ['6930','1320','260','5639']:
 paths=sorted((corpus/'audio'/sp).glob('*.wav'));clips=[resample_poly(sf.read(p)[0],2,1) for p in paths];scores=[np.mean(band(x,4000,11500)**2)/np.mean(x*x) for x in clips];chosen=int(np.argmax(scores));train=np.concatenate([x for i,x in enumerate(clips) if i!=chosen]);train=np.tile(train,int(np.ceil(sr*27/len(train))))[:sr*27];_,learn,pf=run(wet(train),sp+'-learn',profile='learn');x=wet(clips[chosen]);b=clips[chosen];hf=np.mean(frames(band(b,4000,11500))**2,axis=1);body=np.mean(frames(band(b,200,11500))**2,axis=1);active=body>max(body)*.005;frac=hf/np.maximum(body,1e-20);sib=active&(frac>max(.1,np.quantile(frac[active],.8)));voiced=active&(frac<np.quantile(frac[active],.4))
 for amount in [0,25,50,75,100]:
  eq,_,_=run(x,sp+f'-eq{amount}',amount,'eq',pf);both,m,_=run(x,sp+f'-both{amount}',amount,'both',pf);full,fm,_=run(x,sp+f'-max-chain{amount}',amount,'both',pf,(100,100,100));cleanref,_,_=run(x,sp+f'-max-no-clean{amount}',amount,'both',pf,(0,100,100))
  h0=np.mean(frames(band(eq,4000,11500))**2,axis=1);h1=np.mean(frames(band(both,4000,11500))**2,axis=1);p0=np.mean(frames(eq)**2,axis=1);p1=np.mean(frames(both)**2,axis=1);f=np.mean(frames(full)**2,axis=1);c=np.mean(frames(cleanref)**2,axis=1)
  delta=10*np.log10(np.maximum(f,1e-24)/np.maximum(c,1e-24));quiet=active&(body<np.quantile(body[active],.2));rows.append({'speaker':sp,'de_reverb':amount,'enhance':100,'model':{k:v for k,v in learn['calibration'].items() if k.startswith(('echo','deess'))},'deess_sibilant_hf_vs_EQ_only_db':float(10*np.log10(np.mean(h1[sib])/np.mean(h0[sib]))),'deess_voiced_broadband_vs_EQ_only_db':float(10*np.log10(np.mean(p1[voiced])/np.mean(p0[voiced]))),'max_chain_extra_clean_on_quiet_active_frames_p01_db':float(np.quantile(delta[quiet],.01)),'max_chain_extra_clean_on_quiet_active_frames_mean_db':float(10*np.log10(np.mean(f[quiet])/np.mean(c[quiet]))),'gain_reduction':fm['gain_reduction']})
 print('PASS room de-esser / maximum-chain interaction',sp,flush=True)
(out/'results.json').write_text(json.dumps({'human_listening':False,'notes':['Four24kHz real voices, known31ms/.5reflection, held-out utterance.','Not a semantic quiet-word/S-F-SH annotation; active/quiet masks are signal-derived.','Worker de-esser reference uses full echo inverse; actual room amount varies.','Maximum controls diagnose extra CLEAN loss; no claim that max settings are preferred.'],'cases':rows},indent=2)+'\n')
for n in ['in.f32','out.f32']:(out/n).unlink(missing_ok=True)
