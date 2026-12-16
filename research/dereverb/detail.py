"""Local speech-frame protection, not just a whole-utterance average.
Usage: python detail.py CORPUS_DIR RENDER_EXE OUT_DIR
Frame masks are relative-energy heuristics, not human phoneme annotations.
"""
import json,pathlib,subprocess,sys
import numpy as np
import pyloudnorm as pyln
from scipy.signal import fftconvolve
import material
corpus,exe,out=[pathlib.Path(p).resolve() for p in sys.argv[1:4]];out.mkdir(parents=True,exist_ok=True)
sr=48000;meter=pyln.Meter(sr);report={'cases':[],'real_voice_level_invariance':[]}
def run(x):
    a=out/'in.f32';b=out/'out.f32';r=out/'rem.f32';m=out/'metrics.json';x.astype('<f4').tofile(a)
    subprocess.run([str(exe),str(a),str(b),str(r),str(sr),'1',mode,str(amount),'257',str(m)],check=True)
    y=np.fromfile(b,'<f4').astype(float)
    for p in [a,b,r,m]:p.unlink()
    return y
for sp in ['6930','1320','260','5639']:
    dry,ends,quiet,sources=material.stimulus(corpus,sp,sr)
    n=sr//50;N=len(dry)//n*n;fp=lambda x:np.mean(x[:N].reshape(-1,n)**2,axis=1)
    pd=fp(dry);active=pd>max(pd)*.002;low=active&(pd<np.quantile(pd[active],.2))
    for condition in ['dry','office','hall']:
        h,_=material.impulse(condition,sr);wet=fftconvolve(dry,h)[:len(dry)];px=fp(wet)
        for mode in ['sustain','protected','multisustain']:
            for amount in [50,100]:
                y=run(wet);match=meter.integrated_loudness(wet)-meter.integrated_loudness(y)
                frame_gain=10*np.log10(np.maximum(fp(y),1e-24)/np.maximum(px,1e-24))+match
                worst=np.flatnonzero(low)[np.argsort(frame_gain[low])[:5]]
                report['cases'].append({'speaker':sp,'condition':condition,'method':mode,'amount':amount,
                    'active_frames':int(sum(active)),'quiet_frames':int(sum(low)),
                    'active_frame_quantiles_db':list(np.quantile(frame_gain[active],[0,.01,.05,.5,1])),
                    'quiet_frame_quantiles_db':list(np.quantile(frame_gain[low],[0,.01,.05,.5,1])),
                    'quiet_frames_below_minus3db':int(sum(frame_gain[low]<-3)),
                    'worst_quiet_times_seconds':list(worst*.02),'match_gain_db':float(match)})
                if mode=='protected' and amount==100 and condition=='office':
                    for db in [-12,-24,-48]:
                        g=10**(db/20);other=run(wet*g)/g;error=float(max(abs(other-y)))
                        rms_relative=float(10*np.log10(max(np.mean((other-y)**2),1e-30)/max(np.mean(y*y),1e-30)))
                        assert np.isfinite(other).all()
                        report['real_voice_level_invariance'].append({'speaker':sp,'input_db':db,'normalized_peak_error':error,
                            'error_rms_relative_db':rms_relative,'note':'float32 input quantization can move a control threshold crossing; not a claim of bit identity across input levels'})
        print('DONE speech frames',sp,condition,flush=True)
(out/'results.json').write_text(json.dumps(report,indent=2)+'\n')
