"""CLEAN/DYNAMICS factorial experiment in the isolated full-DSP insertion harness.
Usage: python interactions.py CORPUS_DIR CHAIN_EXE OUTPUT_DIR
The unmodified v0.3 LEARN profiles are bundled statistics, not audio recordings.
"""
import json,pathlib,subprocess,sys
import numpy as np
from scipy.signal import fftconvolve
import material
corpus,exe,out=[pathlib.Path(p).resolve() for p in sys.argv[1:4]];out.mkdir(parents=True,exist_ok=True)
here=pathlib.Path(__file__).resolve().parent;sr=48000
report={'stage':'isolated insertion experiment, not shipped VST3','cases':[],'reported_added_samples':0}

def run(x,name,cl,dy,mode,amount,profile,rate=sr,block=257):
    a=out/(name+'.in.f32');b=out/(name+'.out.f32');r=out/(name+'.removed.f32');m=out/(name+'.json')
    x.astype('<f4').tofile(a)
    subprocess.run([str(exe),str(a),str(b),str(r),str(rate),str(cl),'50',str(dy),str(profile),mode,str(amount),str(block),str(m)],check=True)
    y=np.fromfile(b,'<f4').astype(float)
    assert y.shape==x.shape and np.isfinite(y).all()
    for p in [a,b,r,m]:p.unlink()
    return y

for sp in ['6930','1320','260','5639']:
    dry,ends,quiet,sources=material.stimulus(corpus,sp,sr)
    n=sr//50;N=len(dry)//n*n;fp=lambda x:np.mean(x[:N].reshape(-1,n)**2,axis=1)
    active=fp(dry)>max(fp(dry))*.002;quiet_frames=active&(fp(dry)<np.quantile(fp(dry)[active],.2))
    idx=np.arange(len(dry));tail=np.zeros(len(dry),bool);qmask=tail.copy()
    for end in ends:tail|=(idx>=end+int(sr*.12))&(idx<end+int(sr*.8))
    for a,b in quiet:qmask[a:b]=True
    profile=here/'fixtures'/(sp+'-calibration-model3.txt')
    for condition in ['dry','office']:
        h,_=material.impulse(condition,sr);wet=fftconvolve(dry,h)[:len(dry)]
        # scipy convolution is an offline test-data operation; never in the C++ audible path.
        for clean,dynamics in [(0,0),(100,0),(0,100),(100,100),(25,40)]:
                base=run(wet,f'{sp}-{condition}-{clean}-{dynamics}-base',clean,dynamics,'sustain',0,profile)
                for mode in ['sustain','protected']:
                    for amount in [50,100]:
                        y=run(wet,f'{sp}-{condition}-{clean}-{dynamics}-{mode}-{amount}',clean,dynamics,mode,amount,profile)
                        ratio=lambda mask:float(10*np.log10(max(np.mean(y[mask]**2),1e-24)/max(np.mean(base[mask]**2),1e-24)))
                        frame_delta=10*np.log10(np.maximum(fp(y),1e-24)/np.maximum(fp(base),1e-24))
                        report['cases'].append({'speaker':sp,'condition':condition,'clean':clean,'enhance':50,'dynamics':dynamics,'method':mode,'amount':amount,
                            'added_quiet_ending_db':ratio(qmask),'added_tail_db':ratio(tail),
                            'active_frame_p01_db':float(np.quantile(frame_delta[active],.01)),
                            'quiet_frame_min_db':float(min(frame_delta[quiet_frames])),
                            'quiet_frame_p05_db':float(np.quantile(frame_delta[quiet_frames],.05))})
        print('DONE interactions',sp,condition,flush=True)
(out/'results.json').write_text(json.dumps(report,indent=2)+'\n')
