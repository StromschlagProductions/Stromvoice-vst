import pathlib,sys,json,subprocess,hashlib,math
import numpy as np,soundfile as sf,pyloudnorm as pyln
from scipy.signal import butter,sosfilt,resample_poly
# Usage: OLD_RENDER NEW_RENDER LIBRITTS_SELECTED_ROOT OUTPUT [PRIVATE_WAV]
oldexe,newexe,corpus,root=map(lambda p:pathlib.Path(p).resolve(),sys.argv[1:5]);out=root/'raw';out.mkdir(parents=True,exist_ok=True)
sr=48000;meter=pyln.Meter(sr);rows=[];exports=[];sources=[]
def band(x,lo,hi):return sosfilt(butter(4,[lo,hi],fs=sr,btype='bandpass',output='sos'),x)
def load(p):
 x,fs=sf.read(p);x=x if x.ndim==1 else x.mean(axis=1);g=math.gcd(sr,fs);return resample_poly(x,sr//g,fs//g)
def run(x,label,ver,cl=0,en=0,dy=0,dr=0,mode='both'):
 folder=out/label;folder.mkdir(parents=True,exist_ok=True);inp=folder/'input.f32';x.astype('<f4').tofile(inp);name=f'{ver}-CL{cl}-EN{en}-DY{dy}-DR{dr}-{mode}';p=folder/name
 exe=oldexe if ver=='07' else newexe
 subprocess.run([str(exe),str(inp),str(p)+'.f32',str(sr),str(cl),str(en),str(dy),'factory',str(p)+'.json',str(dr),mode],check=True)
 y=np.fromfile(str(p)+'.f32','<f4').astype(float);return y,json.loads(pathlib.Path(str(p)+'.json').read_text())
def frames(x,n):return x[:len(x)//n*n].reshape(-1,n)
def metrics(base,y,event,voiced,quiet):
 n=960;h=np.mean(frames(band(y,4500,11500),n)**2,axis=1);bh=np.mean(frames(band(base,4500,11500),n)**2,axis=1)
 eng=np.mean(frames(y,n)**2,axis=1);beng=np.mean(frames(base,n)**2,axis=1)
 ratio=lambda a,b,m:float(10*np.log10((np.mean(a[m])+1e-30)/(np.mean(b[m])+1e-30))) if m.any() else None
 return dict(event_hf_db=ratio(h,bh,event),voiced_hf_db=ratio(h,bh,voiced),voiced_broad_db=ratio(eng,beng,voiced),quiet_candidate_broad_db=ratio(eng,beng,quiet),peak_dbfs=float(20*np.log10(max(abs(y))+1e-30)),lufs=float(meter.integrated_loudness(y)),over_0dbfs_samples=int(sum(abs(y)>1)))
selection=[]
for sp in ['6930','1320','260','5639']:
 paths=sorted((corpus/'audio'/sp).glob('*.wav'));xs=[load(p) for p in paths];scores=[np.mean(band(x,4500,11500)**2)/(np.mean(x*x)+1e-30) for x in xs];i=int(np.argmax(scores));selection.append((sp,paths[i],xs[i]))
if len(sys.argv)>5:
 private=pathlib.Path(sys.argv[5]);selection.append(('private',private,load(private)))
for label,path,original in selection:
 sources.append(dict(label=label,file=path.name,sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
 for input_db in [0,-12]:
  x=original*10**(input_db/20);case=f'{label}-{input_db}dB';base,_=run(x,case,'08',mode='off');n=960
  hf=np.mean(frames(band(base,4500,11500),n)**2,axis=1);low=np.mean(frames(band(base,120,3000),n)**2,axis=1);power=np.mean(frames(base,n)**2,axis=1)
  active=power>max(power)*.001;ratio=10*np.log10((hf+1e-30)/(low+1e-30));event=active&(ratio>-12)&(hf/(power+1e-30)>.08)
  near=np.convolve(event.astype(int),np.ones(7,dtype=int),mode='same')>0;voiced=active&(ratio<-18)&~near;quiet=(power<max(power)*.01)&(power>max(power)*1e-5)&~near
  variants={'00-LOWCUT':base}
  for en in [25,50,75,100]:
   eq,_=run(x,case,'08',en=en,mode='eq');y,m=run(x,case,'08',en=en)
   row=dict(case=case,stage='ENHANCE',en=en,event_candidates=int(event.sum()),voiced_frames=int(voiced.sum()),**metrics(eq,y,event,voiced,quiet));row['control_max_db']=m['gain_reduction'][3]['max'];rows.append(row)
   if input_db==0 and en in [50,100]:
    old,_=run(x,case,'07',en=en);isolated,_=run(x,case,'08',en=en,mode='deess')
    rows.append(dict(case=case,stage='old-vs-EQ',en=en,**metrics(eq,old,event,voiced,quiet)))
    variants.update({f'EN{en}-EQ':eq,f'EN{en}-OLD07':old,f'EN{en}-NATURAL08':y,f'EN{en}-DEESS-ONLY08':isolated,f'EN{en}-REMOVED':eq-y})
  if input_db==0:
   old75,_=run(x,case,'07',dr=75);new50,_=run(x,case,'08',dr=50);error=float(max(abs(old75-new50)));assert error<2e-7,error
   rows.append(dict(case=case,stage='DEVERB-new50-old75',maximum_sample_difference=error))
   for amount in [0,25,50,75,100]:
    y,m=run(x,case,'08',dr=amount);variants[f'DEVERB-{amount}']=y;rows.append(dict(case=case,stage='DEVERB',amount=amount,measured_energy=m['gain_reduction'][5],**metrics(base,y,event,voiced,quiet)))
   for stage,cl,dy in [('CLEAN',100,0),('DYNAMICS',0,100)]:
    old,_=run(x,case,'07',cl=cl,dy=dy);new,_=run(x,case,'08',cl=cl,dy=dy);assert np.array_equal(old,new),stage
    rows.append(dict(case=case,stage=stage,byte_identical=True))
   for ver in ['07','08']:
    y,m=run(x,case,ver,cl=25,en=50,dy=40,dr=50);variants[f'CHAIN-{ver}']=y;rows.append(dict(case=case,stage=f'CHAIN-{ver}',**metrics(base,y,event,voiced,quiet)))
   variants['DEVERB-100-REMOVED']=base-variants['DEVERB-100']
   if label in ['6930','260','private']:
    # Fixed scalar gain per export, no local normalization. Same crop for every variant.
    start=int(sr*3) if label=='private' else 0;end=min(len(x),start+sr*8);target=meter.integrated_loudness(base[start:end]);gains={k:(0 if 'REMOVED' in k else target-meter.integrated_loudness(v[start:end])) for k,v in variants.items()}
    common=min(0.,-1.-20*np.log10(max(max(abs(v[start:end]))*10**(gains[k]/20) for k,v in variants.items())))
    folder=root/'audio'/label;folder.mkdir(parents=True,exist_ok=True)
    for k,v in variants.items():
     p=folder/f'{k}.wav';sf.write(p,v[start:end]*10**((gains[k]+common)/20),sr,subtype='PCM_24');exports.append(dict(file=str(p.relative_to(root)),match_db=gains[k],common_headroom_db=common,lufs=float(meter.integrated_loudness(sf.read(p)[0])),peak=float(max(abs(v[start:end]))),sha256=hashlib.sha256(p.read_bytes()).hexdigest()))
 print(label,'complete',flush=True)
(root/'results.json').write_text(json.dumps(dict(human_listening=False,candidate_annotation='automatic spectral candidates, not confirmed phonemes',sources=sources,cases=rows,exports=exports),indent=2)+'\n')
# Public numerical subset contains no personal audio or private recording metrics.
(root/'qa-public.json').write_text(json.dumps(dict(human_listening=False,candidate_annotation='automatic spectral candidates, not confirmed phonemes',cases=[r for r in rows if not r['case'].startswith('private')]),indent=2)+'\n')
