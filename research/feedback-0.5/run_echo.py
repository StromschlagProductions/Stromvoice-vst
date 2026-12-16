import sys,pathlib,json
# Usage: CORPUS OUTPUT. Rejected continuous-adaptation prototype, not product code.
root=pathlib.Path(__file__).resolve().parents[2];sys.path.insert(0,str(root/'research/dereverb'))
corpus=pathlib.Path(sys.argv[1]).resolve()
import numpy as np,soundfile as sf
from scipy.signal import fftconvolve,resample_poly
from sparse_echo import inverse
import material
out=pathlib.Path(sys.argv[2]).resolve();out.mkdir(parents=True,exist_ok=True);rows=[]
for speaker in ['6930','1320','260','5639']:
 x,rate=sf.read(next((corpus/speaker).glob('**/*.flac')));sr=16000;x=x[:sr*10];x=np.r_[x,np.zeros(sr)]
 for kind in ['dry','echo7','echo31','echo65','early','office','hall']:
  if kind.startswith('echo'):
   h=np.zeros(round(sr*int(kind[4:])/1000)+1);h[0]=1;h[-1]=.5
  else:h,_=material.impulse(kind,sr)
  wet=fftconvolve(x,h)[:len(x)];y,logs=inverse(wet,sr)
  active=np.abs(x)>max(np.abs(x))*.03
  err=lambda z:float(10*np.log10(np.mean((z-x)**2)/max(np.mean(x*x),1e-20)))
  row={'speaker':speaker,'room':kind,'error_before_db':err(wet),'error_after_db':err(y),'output_change_db':float(10*np.log10(np.mean(y*y)/max(np.mean(wet*wet),1e-20))),'peak_lags_ms':sorted(set(round(z['lag']/sr*1000,2) for z in logs if z['qualified_updates'])),'qualified_updates':max([z['qualified_updates'] for z in logs],default=0)}
  rows.append(row);print(json.dumps(row),flush=True)
  sf.write(out/(speaker+'-'+kind+'-original.wav'),wet,sr,subtype='FLOAT');sf.write(out/(speaker+'-'+kind+'-sparse.wav'),y,sr,subtype='FLOAT')
(out/'results.json').write_text(json.dumps(rows,indent=2)+'\n')
