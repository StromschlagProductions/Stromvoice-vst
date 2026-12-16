"""Synthetic protection, scale and block probes. Usage: python protection.py RENDER_EXE OUTPUT_DIR"""
import pathlib,subprocess,json,sys
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
from scipy.signal import butter,sosfilt
exe=pathlib.Path(sys.argv[1]).resolve();out=pathlib.Path(sys.argv[2]).resolve();out.mkdir(parents=True,exist_ok=True)
sr=48000;rng=np.random.default_rng(42)
def run(x,label,mode,pct=100,rate=sr,block=257):
 a=out/(label+'.in.f32');b=out/(label+'.out.f32');r=out/(label+'.r.f32');m=out/(label+'.json');x.astype('<f4').tofile(a)
 subprocess.run([str(exe),str(a),str(b),str(r),str(rate),'1',mode,str(pct),str(block),str(m)],check=True)
 y=np.fromfile(b,'<f4').astype(float)
 for p in [a,b,r,m]:p.unlink()
 return y
x=np.zeros(sr*6);t=np.arange(sr*4)/sr;v=sum(np.sin(2*np.pi*175*k*t+.3*k)/k for k in range(1,21));v*=.04
fade=np.ones(len(t));fade[:int(sr*.05)]=np.linspace(0,1,int(sr*.05));fade[-sr:]=np.geomspace(1,10**(-24/20),sr);x[sr:5*sr]=v*fade
probes={'harmonic-held-and-quiet-fade':x}
for label,band in [('S-proxy',[4000,7800]),('F-proxy',[800,7800]),('SH-proxy',[1500,6000]),('breath-proxy',[300,6000])]:
 x=np.zeros(sr*3);length=int(sr*.16) if 'breath' in label else int(sr*.32)
 b=sosfilt(butter(3,band,fs=sr,btype='bandpass',output='sos'),rng.normal(size=length));b*=.02/max(np.std(b),1e-24);b*=np.sin(np.linspace(0,np.pi,len(b)))
 x[sr:sr+len(b)]=b;probes[label]=x
report={'description':'mechanism probes, synthesized; not actual held-vowel or breath recordings','probes':[]}
for label,x in probes.items():
 for mode in ['sustain','protected','multisustain','modulation','latepower','prediction']:
  y=run(x,label+'-'+mode,mode)
  active=x!=0;ratio=10*np.log10(max(np.sum(y[active]**2),1e-24)/max(np.sum(x[active]**2),1e-24))
  sections={}
  if label.startswith('harmonic'):
   for name,a,b in [('held',2*sr,3*sr),('quiet-fade',4*sr,5*sr),('quiet-last-200ms',int(4.8*sr),5*sr)]:sections[name]=float(10*np.log10(np.sum(y[a:b]**2)/np.sum(x[a:b]**2)))
  report['probes'].append({'probe':label,'method':mode,'energy_change_db':float(ratio),'sections':sections})
  if mode in ['sustain','protected','multisustain']:
   sf.write(out/(label+'-'+mode+'.wav'),y,sr,subtype='PCM_24')
 sf.write(out/(label+'-ORIGINAL.wav'),x,sr,subtype='PCM_24')
# Relative-level invariance and actual renderer block slicing, with sustained activity + decays.
n=sr*2;tt=np.arange(n)/sr;source=rng.normal(size=n)*.02*np.minimum(1,np.exp(-(tt-.2)*8));source[:sr//10]=0
report['level_invariance']=[];report['block_invariance']=[]
for mode in ['sustain','protected','multisustain']:
 base=run(source,'reference-'+mode,mode)
 for level in [-12,-24,-48]:
  g=10**(level/20);y=run(source*g,'level-'+mode+str(level),mode)/g
  err=float(max(abs(y-base)));assert err<2e-7,(mode,level,err)
  report['level_invariance'].append({'method':mode,'input_db':level,'peak_normalized_error':err})
 for block in [1,7,31,64,511,2048]:
  y=run(source,'block-'+mode+str(block),mode,block=block);assert np.array_equal(y,base)
  report['block_invariance'].append({'method':mode,'block':block,'bit_identical':True})
(out/'results.json').write_text(json.dumps(report,indent=2)+'\n')
for p in report['probes']:
 if p['method'] in ['sustain','protected','multisustain']:print(p)
print('PASS: level and block invariance')
