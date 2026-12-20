"""Private-by-default integrated sustain QA; no audio/metrics are committed by this runner.
Usage: BASELINE_RENDER NEW_RENDER CORPUS OUT [PRIVATE_WAV [REAL_ROOM_DIR]]
Fixed constants were selected on separate synthetic 30/150-ms noise+tone decays.
This matrix is counterchecking, not a listening acceptance or a reference-plugin clone.
"""
import pathlib,sys,subprocess,json,hashlib
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
from scipy.signal import fftconvolve,resample_poly
root=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'research/dereverb'));import material
old,new,corpus,out=map(lambda p:pathlib.Path(p).resolve(),sys.argv[1:5]);out.mkdir(parents=True,exist_ok=True)
rows=[];exports=[];sources=[]
def dbpower(y):return float(10*np.log10(max(1e-30,np.mean(y*y))))
def run(x,sr,name,amount=0,controls=(0,0,0),exe=None,mode='both',profile='factory'):
    exe=exe or new;src=out/'input.f32';dst=out/(name+'.f32');metrics=out/(name+'.json')
    x.astype('<f4').tofile(src)
    subprocess.run([str(exe),str(src),str(dst),str(sr),*map(str,controls),str(profile),str(metrics),str(amount),mode],check=True,stdout=subprocess.DEVNULL)
    y=np.fromfile(dst,'<f4').astype(float);assert y.shape==x.shape and np.isfinite(y).all(),name
    return y,json.loads(metrics.read_text()),str(metrics)+'.profile'
def export(name,variants,sr):
    folder=out/'audio'/name;folder.mkdir(parents=True,exist_ok=True);meter=pyln.Meter(sr)
    adjust={k:(0 if 'DIFFERENCE' in k else -23-meter.integrated_loudness(v)) for k,v in variants.items()}
    peak=max(max(abs(v))*10**(adjust[k]/20) for k,v in variants.items());head=min(0.,-3-20*np.log10(max(1e-20,peak)))
    files=[]
    for label,y in variants.items():
        raw=folder/(label+'-RAW.wav');matched=folder/(label+'-MATCHED.wav')
        sf.write(raw,y,sr,subtype='FLOAT');sf.write(matched,y*10**((adjust[label]+head)/20),sr,subtype='FLOAT')
        files.append({'raw':raw.relative_to(out).as_posix(),'matched':matched.relative_to(out).as_posix(),'match_db':float(adjust[label]),'shared_headroom_db':float(head),'raw_sample_peak_dbfs':float(20*np.log10(max(1e-20,max(abs(y))))),'raw_lufs':float(meter.integrated_loudness(y)),'raw_sha256':hashlib.sha256(raw.read_bytes()).hexdigest()})
    exports.append({'group':name,'files':files})
for sp in ['6930','1320','260','5639']:
    sr=48000;x,ends,quiet,src=material.stimulus(corpus,sp,sr);sources+=src
    tail=np.r_[*[np.arange(n,min(len(x),n+int(sr*.7))) for n in ends]]
    qidx=np.r_[*[np.arange(a,b) for a,b in quiet]]
    dryref,_,_=run(x,sr,sp+'-dry-reference')
    for kind in ['dry','early','small','office','hall']:
        h,rir=material.impulse(kind,sr);wet=fftconvolve(x,h)[:len(x)];variants={};base=None
        for amount in [0,25,50,75,100]:
            name=f'{sp}-{kind}-{amount}';y,m,_=run(wet,sr,name,amount)
            if amount==0:base=y
            gaincurve=10*np.log10(np.maximum(np.mean(y[:len(y)//960*960].reshape(-1,960)**2,axis=1),1e-24)/np.maximum(np.mean(base[:len(y)//960*960].reshape(-1,960)**2,axis=1),1e-24))
            active=np.mean(dryref[:len(y)//960*960].reshape(-1,960)**2,axis=1)>np.max(dryref**2)*.0001
            rows.append({'test':'known_reference','speaker':sp,'kind':kind,'amount':amount,'rir':rir,'tail_change_db':dbpower(y[tail])-dbpower(base[tail]),'quiet_ending_change_db':dbpower(y[qidx])-dbpower(base[qidx]),'active_20ms_gain_p01_db':float(np.quantile(gaincurve[active],.01)),'before_error_db':dbpower(base-dryref)-dbpower(dryref),'after_error_db':dbpower(y-dryref)-dbpower(dryref),'peak_dbfs':float(20*np.log10(max(1e-20,max(abs(y))))),'calibration_valid':m['calibration']['valid']})
            variants[f'NEW-{amount:03d}']=y
        if kind in ['early','office']:
            before,_,_=run(wet,sr,sp+'-'+kind+'-old100',100,exe=old)
            full,_,_=run(wet,sr,sp+'-'+kind+'-full100',100,(25,50,40))
            beforefull,_,_=run(wet,sr,sp+'-'+kind+'-full-old100',100,(25,50,40),old)
            variants.update({'OLD-100':before,'KNOWN-DRY':dryref,'FULL-NEW-100':full,'FULL-OLD-100':beforefull,'DIFFERENCE-ZERO-MAX':base-variants['NEW-100']})
            export(sp+'-'+kind,{k:v[-sr*10:] for k,v in variants.items()},sr)
    # Same calibration and identical input for DYNAMICS regression at all macro knots.
    for amount in [0,25,50,75,100]:
        a,_,_=run(x,sr,sp+f'-dyn-new-{amount}',0,(0,0,amount))
        b,_,_=run(x,sr,sp+f'-dyn-old-{amount}',0,(0,0,amount),old)
        rows.append({'test':'dynamics_regression','speaker':sp,'amount':amount,'samplewise_identical':bool(np.array_equal(a,b)),'max_abs_error':float(max(abs(a-b)))})
    print('Integrated voice matrix',sp,flush=True)
# New synthetic forms/time constants and spacing, excluded from fitting.
sr=48000;rng=np.random.default_rng(72881)
for shape,tau in [('noise',.04),('sine',.3),('harmonic',.9),('linear',.25)]:
    t=np.arange(sr*4)/sr;env=np.where(t<.2,1,np.exp(-(t-.2)/tau))
    if shape=='linear':env=np.where(t<.2,1,np.maximum(0,1-(t-.2)/tau))
    carrier=rng.normal(size=len(t)) if shape=='noise' else (np.cos(2*np.pi*347*t) if shape=='sine' else sum(np.cos(2*np.pi*137*k*t)/k for k in range(1,12)))
    carrier/=max(abs(carrier));base=None
    for scale in [-36,-18,-6]:
        x=carrier*env*10**(scale/20)
        for amount in [0,25,50,75,100]:
            y,_,_=run(x,sr,f'holdout-{shape}-{abs(scale)}-{amount}',amount)
            if amount==0:base=y
            a,b=int(sr*.35),int(sr*.7)
            rows.append({'test':'synthetic_holdout','shape':shape,'tau':tau,'scale_dbfs':scale,'amount':amount,'tail_change_db':dbpower(y[a:b])-dbpower(base[a:b])})
for gap in [.02,.08,.25,1.0]:
    n=int(sr*(1.4+gap));t=np.arange(n)/sr;x=np.zeros(n);carrier=.18*np.cos(2*np.pi*723*t)
    a,b=int(sr*.2),int(sr*(.2+gap));x[:a]=carrier[:a];x[b:b+a]=carrier[b:b+a]
    base,_,_=run(x,sr,f'gap-{gap}-zero')
    y,_,_=run(x,sr,f'gap-{gap}-max',100)
    rows.append({'test':'event_recovery','gap_seconds':gap,'second_attack_first5ms_gain_db':dbpower(y[b:b+240])-dbpower(base[b:b+240]),'second_held_gain_db':dbpower(y[b+4800:b+7200])-dbpower(base[b+4800:b+7200])})
if len(sys.argv)>5 and sys.argv[5] != '-':
    p=pathlib.Path(sys.argv[5]);x,sr=sf.read(p);assert x.ndim==1;variants={};base=None
    for amount in [0,25,50,75,100]:
        y,m,_=run(x,sr,f'private-isolated-{amount}',amount)
        if amount==0:base=y
        variants[f'NEW-{amount:03d}']=y
        rows.append({'test':'private','chain':'isolated','amount':amount,'rms_dbfs':dbpower(y),'sample_peak_dbfs':float(20*np.log10(max(abs(y)))),'same_as_zero':bool(np.array_equal(y,base))})
    export('PRIVATE-isolated',{'ORIGINAL':x,**variants,'DIFFERENCE-ZERO-MAX':base-variants['NEW-100']},sr)
    full={}
    for amount in [0,25,50,75,100]:
        y,_,_=run(x,sr,f'private-full-{amount}',amount,(25,50,40));full[f'NEW-{amount:03d}']=y
    before,_,_=run(x,sr,'private-full-old',100,(25,50,40),old);full['OLD-100']=before
    export('PRIVATE-full',full,sr)
if len(sys.argv)>6:
    room=pathlib.Path(sys.argv[6])
    for p in sorted(room.glob('*.wav')):
        x,sr=sf.read(p);x=np.mean(x,axis=1) if x.ndim>1 else x
        tracks={}
        for amount in [0,50,100]:
            y,_,_=run(x,sr,p.stem+f'-room-{amount}',amount);tracks[f'NEW-{amount:03d}']=y
        export('REALROOM-'+p.stem,tracks,sr)
        rows.append({'test':'real_room','file':p.name,'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'sample_rate':sr,'change_rms_db':dbpower(tracks['NEW-100'])-dbpower(tracks['NEW-000']),'dry_reference_available':False})
(out/'results.json').write_text(json.dumps({'version':'0.8.0','model':7,'human_listening':False,'split':'Constants selected using separate 30/150ms synthetic tone+noise decays. No constants fitted to this voice/room/new-form matrix.','cases':rows,'exports':exports,'source_attribution':sources,'real_room_sources':json.loads((pathlib.Path(sys.argv[6])/'sources.json').read_text()) if len(sys.argv)>6 else []},indent=2)+'\n')
print('SUSTAIN_QA_COMPLETE',flush=True)
