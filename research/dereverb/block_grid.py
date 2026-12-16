"""Actual CLI wrapper partition invariance across rates/channels, during active attenuation.
Usage: python block_grid.py RENDER_EXE OUT_DIR
"""
import json,pathlib,subprocess,sys
import numpy as np
exe,out=[pathlib.Path(p).resolve() for p in sys.argv[1:3]];out.mkdir(parents=True,exist_ok=True)
report=[];rng=np.random.default_rng(128)
for sr in [8000,16000,22050,44100,48000,96000,192000,384000]:
    for channels in [1,2]:
        t=np.arange(int(sr*.85))/sr
        x=rng.normal(size=(len(t),channels))*.03*np.exp(-np.maximum(0,t-.1)*15)[:,None]
        for mode in ['sustain','protected']:
            reference=None
            for block in [1,7,31,64,511,2048]:
                a=out/'in.f32';b=out/'out.f32';r=out/'removed.f32';m=out/'metrics.json'
                x.astype('<f4').tofile(a)
                subprocess.run([str(exe),str(a),str(b),str(r),str(sr),str(channels),mode,'100',str(block),str(m)],check=True)
                y=np.fromfile(b,'<f4').reshape(x.shape)
                if reference is None:reference=y
                assert np.array_equal(y,reference),(sr,channels,mode,block)
                assert np.isfinite(y).all()
                report.append({'sample_rate':sr,'channels':channels,'method':mode,'block':block,'bit_identical_to_block1':True})
                for p in [a,b,r,m]:p.unlink()
        print('DONE partitions',sr,channels,flush=True)
(out/'results.json').write_text(json.dumps(report,indent=2)+'\n')
