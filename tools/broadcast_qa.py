"""Private-by-default real-voice Broadcast comparison. No audio or personal metrics enter git.
Usage: V10_RENDER CURRENT_RENDER LIBRITTS_SELECTED_ROOT OUTPUT [PRIVATE_WAV]
Automated spectral/energy windows are not human phoneme or listening annotations.
"""
import sys,pathlib,subprocess,json,hashlib,math
import numpy as np,soundfile as sf,pyloudnorm as pyln
from scipy.signal import butter,sosfilt,resample_poly
old,new,corpus,out=map(lambda p:pathlib.Path(p).resolve(),sys.argv[1:5]);out.mkdir(parents=True,exist_ok=True);sr=48000;meter=pyln.Meter(sr);rows=[];sources=[];exports=[]
def load(p):
 x,fs=sf.read(p);x=x if x.ndim==1 else x.mean(axis=1);g=math.gcd(sr,fs);return resample_poly(x,sr//g,fs//g)
def band(x,lo,hi):return sosfilt(butter(4,[lo,hi],fs=sr,btype='bandpass',output='sos'),x)
def run(x,label,broadcast=0,en=50,dy=50,cl=25,mode='both',previous=False):
 folder=out/label;folder.mkdir(parents=True,exist_ok=True);src=folder/'input.f32';src.write_bytes(x.astype('<f4').tobytes());name=f'{"OLD10" if previous else "NEW11"}-BC{broadcast}-E{en}-D{dy}-C{cl}-{mode}';p=folder/name
 cmd=[str(old if previous else new),str(src),str(p)+'.f32',str(sr),str(cl),str(en),str(dy),'factory',str(p)+'.json','0',mode]
 if not previous:cmd.append(str(broadcast))
 subprocess.run(cmd,check=True);y=np.fromfile(str(p)+'.f32','<f4').astype(float);assert np.isfinite(y).all();return y,json.loads(pathlib.Path(str(p)+'.json').read_text()),str(p)+'.json.trace.csv'
def power_db(y):return float(10*np.log10(np.mean(y*y)+1e-30))
def stats(y):return dict(lufs=float(meter.integrated_loudness(y)),sample_peak_dbfs=float(20*np.log10(max(abs(y))+1e-30)),rms_dbfs=power_db(y),over_0dbfs_samples=int(sum(abs(y)>1)))
selection=[]
for sp in ['6930','1320','260','5639']:
 paths=sorted((corpus/'audio'/sp).glob('*.wav'));clips=[load(p) for p in paths];scores=[np.mean(band(x,4500,11500)**2)/(np.mean(x*x)+1e-30) for x in clips];i=int(np.argmax(scores));original=clips[i];v=np.tile(original,int(np.ceil(sr*6/len(original))))[:sr*6].copy();v[-sr//3:]*=np.linspace(1,.25,sr//3)
 rng=np.random.default_rng(44);quiet=np.zeros(sr);longpause=np.zeros(sr*3);x=np.r_[v*.316,quiet,v,quiet,v*1.585,longpause];fan=sosfilt(butter(2,700,fs=sr,output='sos'),rng.normal(size=len(x)));fan*=.00035/np.sqrt(np.mean(fan*fan));x+=fan
 selection.append((sp,paths[i],x,[(0,6),(7,13),(14,20)],(21,23)))
if len(sys.argv)>5:
 p=pathlib.Path(sys.argv[5]);selection.append(('private',p,load(p),[],None))
for label,path,original,segments,pause in selection:
 sources.append(dict(label=label,file=path.name,sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
 for input_db in [0,-12]:
  x=original*10**(input_db/20);case=f'{label}-{input_db}dB';variants={}
  a,ma,_=run(x,case,previous=True);off,mo,_=run(x,case);assert np.array_equal(a,off),(case,'OFF regression');variants['01-v10']=a;variants['02-v11-OFF']=off
  rows.append(dict(case=case,test='OFF-regression',samplewise_identical=True,**stats(off)))
  for en,dy in [(50,50),(85,85)]:
   y,m,trace=run(x,case,1,en,dy);key=f'03-BROADCAST-E{en}-D{dy}';variants[key]=y;table=np.genfromtxt(trace,delimiter=',',names=True)
   row=dict(case=case,test='full-chain',enhance=en,dynamics=dy,**stats(y),rider_db_min=float(min(table['rider_db'])),rider_db_max=float(max(table['rider_db'])),body_gr_p50=float(np.quantile(table['broadcast_body_db'],.5)),body_gr_max=float(max(table['broadcast_body_db'])),peak_gr_max=float(max(table['broadcast_peak_db'])),eq_snapshot_db={k:float(np.median(table[k])) for k in ['eq150_db','eq400_db','eq2800_db','eq8000_db']})
   if label!='private':
    row['quiet_normal_emphatic_rms_dbfs']=[power_db(y[int(a*sr):int(b*sr)]) for a,b in [(0,6),(7,13),(14,20)]];row['established_pause_gain_db']=power_db(y[21*sr:23*sr])-power_db(off[21*sr:23*sr])
   rows.append(row)
  if input_db==0:
   for amount in [0,25,50,75,100]:
    y,m,t=run(x,case,1,0,amount,0);rows.append(dict(case=case,test='DYNAMICS',amount=amount,**stats(y)))
   for amount in [50,100]:
    eq,_,_=run(x,case,1,amount,0,0,'eq');both,_,_=run(x,case,1,amount,0,0);isolated,_,_=run(x,case,1,amount,0,0,'deess');variants.update({f'EN{amount}-EQ':eq,f'EN{amount}-BOTH':both,f'EN{amount}-DEESS-ONLY':isolated,f'EN{amount}-REMOVED':eq-both})
    n=960;f=lambda a:a[:len(a)//n*n].reshape(-1,n);low=np.mean(f(band(x,120,3000))**2,axis=1);high=np.mean(f(band(x,4500,11500))**2,axis=1);active=low>max(low)*.001;ratio=10*np.log10((high+1e-30)/(low+1e-30));events=active&(ratio>-12);voiced=active&(ratio<-18)&~(np.convolve(events,np.ones(7),mode='same')>0)
    h1=np.mean(f(band(eq,4500,11500))**2,axis=1);h2=np.mean(f(band(both,4500,11500))**2,axis=1)
    ratio_db=lambda mask:float(10*np.log10((np.mean(h2[mask])+1e-30)/(np.mean(h1[mask])+1e-30))) if mask.any() else None
    rows.append(dict(case=case,test='deesser-proxy',enhance=amount,automatic_event_frames=int(events.sum()),event_hf_db=ratio_db(events),voiced_hf_db=ratio_db(voiced)))
   if label in ['6930','260','private']:
    # Same 8s crop, fixed gain per file; raw FLOAT exports retain all original peaks.
    start=sr*7 if label!='private' else sr*3;end=min(len(x),start+sr*8);target=meter.integrated_loudness(off[start:end]);gains={k:(0 if 'REMOVED' in k else target-meter.integrated_loudness(v[start:end])) for k,v in variants.items()};head=min(0.,-1.-20*np.log10(max(max(abs(v[start:end]))*10**(gains[k]/20) for k,v in variants.items())))
    folder=out/'audio'/label;folder.mkdir(parents=True,exist_ok=True)
    for k,v in variants.items():
     p=folder/(k+'-MATCHED.wav');sf.write(p,v[start:end]*10**((gains[k]+head)/20),sr,subtype='PCM_24');sf.write(folder/(k+'-RAW.wav'),v[start:end],sr,subtype='FLOAT');exports.append(dict(file=p.relative_to(out).as_posix(),match_db=gains[k],common_headroom_db=head,sha256=hashlib.sha256(p.read_bytes()).hexdigest()))
 print(label,'complete',flush=True)
(out/'results.json').write_text(json.dumps(dict(human_listening=False,candidates='automatic spectral candidates, not confirmed phonemes',sources=sources,cases=rows,exports=exports),indent=2)+'\n')
(out/'public-results.json').write_text(json.dumps(dict(human_listening=False,cases=[r for r in rows if not r['case'].startswith('private')]),indent=2)+'\n')
