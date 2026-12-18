import sys,pathlib,subprocess,json
import numpy as np,soundfile as sf
# Usage: BASELINE04_RENDER NEW_RENDER OUTPUT
out=pathlib.Path(sys.argv[3]).resolve();out.mkdir(parents=True,exist_ok=True);sr=48000;t=np.arange(sr*4)/sr;stop=1.;x=.0001*np.sin(2*np.pi*1000*t)+.4*np.sin(2*np.pi*1000*t)*(t<stop);p=out/'input.f32';x.astype('<f4').tofile(p);rows=[]
for version,exe in [('baseline',str(pathlib.Path(sys.argv[1]).resolve())),('current',str(pathlib.Path(sys.argv[2]).resolve()))]:
 for settings in [(0,0),(50,40)]:
  base=None
  for amount in [0,25,50,75,100]:
   name=f'{version}-E{settings[0]}-D{settings[1]}-C{amount}';target=out/(name+'.f32');metrics=out/(name+'.json')
   subprocess.run([exe,str(p),str(target),str(sr),str(amount),str(settings[0]),str(settings[1]),'factory',str(metrics)],check=True)
   y=np.fromfile(target,'<f4').astype(float)
   if amount==0:base=y
   size=480;count=len(y)//size;power=np.mean(y[:count*size].reshape(-1,size)**2,axis=1);ref=np.mean(base[:count*size].reshape(-1,size)**2,axis=1);curve=10*np.log10(np.maximum(power,1e-30)/np.maximum(ref,1e-30));time=np.arange(count)*.01+.005-stop
   crossings={}
   for db in [3,6,12,20,28]:
    hits=np.flatnonzero((time>=0)&(curve<=-db));crossings[str(db)]=None if len(hits)==0 else float(time[hits[0]])
   row={'version':version,'enhance':settings[0],'dynamics':settings[1],'clean':amount,'crossings_seconds_after_speech_stop':crossings,'measured_curve_db':curve.tolist(),'time_seconds_after_stop':time.tolist()};rows.append(row);print(name,crossings,flush=True)
   sf.write(out/(name+'.wav'),y,sr,subtype='PCM_24');target.unlink()
(out/'results.json').write_text(json.dumps({'actual_audio_energy':True,'signal':'1kHz burst ending at exactly1s plus persistent -80dBFS peak1kHz background, no silence assumption','sample_rate':sr,'cases':rows},indent=2)+'\n')
