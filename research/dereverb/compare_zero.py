"""Byte identity: unmodified baseline renderer versus isolated insertion at zero percent.
Usage: python compare_zero.py CORPUS_DIR BASELINE_RENDER_EXE CHAIN_EXE OUT_DIR
Build the baseline from the unchanged root project with -DAUDIO_DSP_ONLY=ON.
"""
import hashlib,json,pathlib,subprocess,sys
import numpy as np
import material
corpus,base,chain,out=[pathlib.Path(p).resolve() for p in sys.argv[1:5]];out.mkdir(parents=True,exist_ok=True)
here=pathlib.Path(__file__).resolve().parent;report=[]
for sp in ['6930','1320','260','5639']:
    x,*_=material.stimulus(corpus,sp);inp=out/'input.f32';x.astype('<f4').tofile(inp)
    profile=here/'fixtures'/(sp+'-calibration-model3.txt')
    for clean,enhance,dynamics in [(0,0,0),(100,100,100)]:
        old,new,removed,metrics=[out/n for n in ['baseline.f32','new.f32','removed.f32','metrics.json']]
        subprocess.run([str(base),str(inp),str(old),'48000',str(clean),str(enhance),str(dynamics),str(profile),str(metrics)],check=True)
        subprocess.run([str(chain),str(inp),str(new),str(removed),'48000',str(clean),str(enhance),str(dynamics),str(profile),'protected','0','257',str(metrics)],check=True)
        assert old.read_bytes()==new.read_bytes()
        assert not np.any(np.fromfile(removed,'<f4'))
        report.append({'speaker':sp,'clean':clean,'enhance':enhance,'dynamics':dynamics,'dereverb':0,'bit_identical':True,'output_sha256':hashlib.sha256(new.read_bytes()).hexdigest()})
        for p in [old,new,removed,metrics]:p.unlink()
    inp.unlink();print('PASS zero neutrality',sp,flush=True)
(out/'results.json').write_text(json.dumps(report,indent=2)+'\n')
