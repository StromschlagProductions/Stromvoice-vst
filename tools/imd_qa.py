"""Steady two-tone alias/IMD regression probe. Offline only; no human listening claim."""
import json,pathlib,subprocess,sys
import numpy as np
exe,out=pathlib.Path(sys.argv[1]).resolve(),pathlib.Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
results=[]
for sr in [44100,48000]:
    time=np.arange(sr*4)/sr;x=.04*np.sin(2*np.pi*7000*time)+.04*np.sin(2*np.pi*11000*time)
    for name,macros in [('ENHANCE100',[0,100,0]),('ALL100',[100,100,100])]:
        a,b,m=[out/(name+'-'+str(sr)+suffix) for suffix in ['.input.f32','.output.f32','.json']]
        np.asarray(x,'<f4').tofile(a)
        subprocess.run([str(exe),str(a),str(b),str(sr),*map(str,macros),'factory',str(m)],check=True)
        y=np.fromfile(b,'<f4').astype(float)[-sr*2:];spectrum=np.fft.rfft(y);power=abs(spectrum)**2;freq=np.fft.rfftfreq(len(y),1/sr)
        keep=(abs(freq-7000)<1)|(abs(freq-11000)<1)
        residual=float(10*np.log10(np.sum(power[~keep])/np.sum(power[keep])))
        assert residual<-38,(sr,name,residual)
        results.append({'sample_rate':sr,'mode':name,'residual_dbc':residual})
        a.unlink();b.unlink()
(out/'imd-results.json').write_text(json.dumps(results,indent=2)+'\n')
print('PASS:44.1/48kHz steady two-tone probe',results)
