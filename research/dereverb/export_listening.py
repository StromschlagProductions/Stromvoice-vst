"""Curated PCM24 listening comparisons; no subjective verdict is generated.
Usage: python export_listening.py CORPUS_DIR ROOM_DIR RENDER_EXE OUTPUT_DIR [CHAIN_EXE]
Processing always uses the FULL stimulus before an eight-second excerpt is selected.
"""
import hashlib,json,pathlib,subprocess,sys,os
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
from scipy.signal import fftconvolve,resample_poly
import material
corpus,room,exe,out=[pathlib.Path(p).resolve() for p in sys.argv[1:5]]
chain_exe=pathlib.Path(sys.argv[5]).resolve() if len(sys.argv)>5 else None
out.mkdir(parents=True,exist_ok=True);sr=48000;meter=pyln.Meter(sr)
report={'sample_rate':sr,'format':'mono PCM24','human_listening':False,'folders':[]}
critical_only=os.environ.get('DEREVERB_CRITICAL_ONLY')=='1'
chain_only=os.environ.get('DEREVERB_CHAIN_ONLY')=='1'
if critical_only or chain_only:
    report=json.loads((out/'listening-readback.json').read_text())
    report['folders']=[f for f in report['folders'] if not (critical_only and f['folder'].endswith('/critical-quiet-speech')) and not (chain_only and '/chain-' in f['folder'])]
labels={'sustain':'SUSTAIN-BB','protected':'SPEECH-GUARD-BB','multisustain':'MULTIBAND','modulation':'ALT-MODULATION','decay':'ALT-DECAY','latepower':'ALT-LATEPOWER','prediction':'ALT-PREDICTION'}

def loud(x):
    v=float(meter.integrated_loudness(x))
    return v if np.isfinite(v) else None
def render(x,mode,amount):
    a=out/'scratch-input.f32';b=out/'scratch-output.f32';r=out/'scratch-removed.f32';m=out/'scratch.json'
    x.astype('<f4').tofile(a)
    subprocess.run([str(exe),str(a),str(b),str(r),str(sr),'1',mode,str(amount),'257',str(m)],check=True)
    y=np.fromfile(b,'<f4').astype(float);removed=np.fromfile(r,'<f4').astype(float)
    assert np.isfinite(y).all() and np.array_equal(removed,(x.astype('<f4')-y.astype('<f4')).astype(float))
    for p in [a,b,r,m]:p.unlink()
    return y,removed
def export(folder,dry,wet,variants,start,source,baseline_name='00-ORIGINAL-ROOM-0'):
    stop=min(len(wet),start+sr*8);wet=wet[start:stop];dry=None if dry is None else dry[start:stop]
    target=loud(wet);assert target is not None
    tracks={baseline_name:(wet,False,0.,'zero percent reference; see source metadata for the surrounding processing chain')}
    if dry is not None:
        delta=target-loud(dry);tracks['01-KNOWN-DRY-REFERENCE']=(dry*10**(delta/20),True,delta,'dry reference, scalar loudness matched')
    for name,(y,r) in variants.items():
        y=y[start:stop];r=r[start:stop];delta=target-loud(y)
        tracks[name+'-MATCHED']=(y*10**(delta/20),True,delta,'processed, scalar loudness matched')
        tracks[name+'-REMOVED-RAW']=(r,False,0.,'actual float32 input minus UNMATCHED processed output;not normalized')
    peak=max(float(max(abs(x))) for x,_,_,_ in tracks.values())
    common=min(1.,10**(-3/20)/max(peak,1e-24));folder.mkdir(parents=True,exist_ok=True)
    entries={};reference=None
    for name,(x,match,delta,description) in tracks.items():
        path=folder/(name+'.wav');correction=0.
        for attempt in range(12):
            sf.write(path,x*common*10**(correction/20),sr,subtype='PCM_24')
            actual,rate=sf.read(path);level=loud(actual)
            assert rate==sr and len(actual)==len(wet) and max(abs(actual))<.999
            if reference is None:reference=level
            if not match or abs(level-reference)<.01:break
            correction+=reference-level
        if match:assert abs(level-reference)<.05,(name,level,reference)
        entries[path.name]={'description':description,'lufs':level,'sample_peak_dbfs':float(20*np.log10(max(max(abs(actual)),1e-12))),
                            'matching_gain_db':delta+correction if match else None,'match_error_lu':level-reference if match else None,
                            'sha256':hashlib.sha256(path.read_bytes()).hexdigest()}
    details={'folder':folder.relative_to(out).as_posix(),'source':source,'excerpt_start_seconds':start/sr,'seconds':len(wet)/sr,
             'common_gain_db':float(20*np.log10(common)),'files':entries}
    (folder/'comparison.json').write_text(json.dumps(details,indent=2)+'\n')
    report['folders'].append(details)

for sp in ['6930','1320','260','5639']:
    dry,ends,quiet,sources=material.stimulus(corpus,sp,sr)
    start=max(0,ends[0]-int(sr*4.5))
    for condition in ([] if critical_only or chain_only else ['dry','office','hall','early'] if sp=='6930' else ['dry','office']):
        h,rir=material.impulse(condition,sr);wet=fftconvolve(dry,h)[:len(dry)]
        choices=[(m,p) for m in ['sustain','protected'] for p in [25,50,75,100]]+[(m,p) for m in ['multisustain'] for p in [50,100]] if condition=='office' else [(m,100) for m in ['sustain','protected','multisustain']]
        if sp=='6930' and condition=='office':choices += [(m,100) for m in ['modulation','decay','latepower','prediction']]
        variants={labels[m]+f'-{p}':render(wet,m,p) for m,p in choices}
        export(out/sp/condition,dry,wet,variants,start,{'sources':sources,'room':rir,'quiet_endings':'last actual350ms faded by up to12dB;two utterances separated by1.1s gaps'})
        print('EXPORTED',sp,condition,flush=True)
    if sp in ['1320','5639'] and not chain_only:
        focus={'1320':4.90,'5639':4.28}[sp]
        h,rir=material.impulse('office',sr);wet=fftconvolve(dry,h)[:len(dry)]
        choices=[(m,p) for m in ['sustain','protected'] for p in [50,100]]+[('multisustain',100)]
        variants={labels[m]+f'-{p}':render(wet,m,p) for m,p in choices}
        export(out/sp/'critical-quiet-speech',dry,wet,variants,int(round(max(0.,focus-2.5)*sr)),
               {'sources':sources,'room':rir,'focus_seconds_in_full_stimulus':focus,'reason':'automatically flagged quiet20ms speech-reference frames; no human phoneme annotation'})
        print('EXPORTED critical quiet speech',sp,flush=True)
    if sp=='260' and chain_exe is not None and not critical_only:
        h,rir=material.impulse('office',sr);wet=fftconvolve(dry,h)[:len(dry)]
        profile=pathlib.Path(__file__).parent/'fixtures/260-calibration-model3.txt'
        for clean,dynamics,label in [(25,40,'chain-defaults'),(100,100,'chain-max-clean-dynamics')]:
            variants={};baseline=None
            for amount in [0,50,100]:
                a=out/'scratch-input.f32';b=out/'scratch-output.f32';r=out/'scratch-removed.f32';m=out/'scratch.json'
                wet.astype('<f4').tofile(a)
                subprocess.run([str(chain_exe),str(a),str(b),str(r),str(sr),str(clean),'50',str(dynamics),str(profile),'protected',str(amount),'257',str(m)],check=True)
                y=np.fromfile(b,'<f4').astype(float);removed=np.fromfile(r,'<f4').astype(float)
                if amount==0:baseline=y;assert not np.any(removed)
                else:variants[f'SPEECH-GUARD-BB-{amount}']=(y,removed)
                for p in [a,b,r,m]:p.unlink()
            export(out/sp/label,None,baseline,variants,0,{'sources':sources,'room':rir,'baseline':'complete unchangedv0.3 DSP, additional prototype at0 percent','clean':clean,'enhance':50,'dynamics':dynamics,'calibration_model':3},baseline_name='00-STROMVOICE-v0.3-DE-REVERB-0')
            print('EXPORTED chain',label,flush=True)
sources=json.loads((room/'sources.json').read_text())
for i,src in enumerate(sources):
    if critical_only or chain_only:break
    if i%2:continue
    x,rate=sf.read(room/src['local']);assert rate==16000
    wet=np.pad(resample_poly(x,3,1),(sr//2,sr));end=sr//2+len(x)*3;start=max(0,end-int(sr*5))
    choices=[(m,p) for m in ['sustain','protected'] for p in [25,50,75,100]]+[('multisustain',50),('multisustain',100)]
    variants={labels[m]+f'-{p}':render(wet,m,p) for m,p in choices}
    export(out/'REAL-ROOM'/pathlib.Path(src['local']).stem,None,wet,variants,start,src)
    print('EXPORTED room',src['local'],flush=True)
(out/'listening-readback.json').write_text(json.dumps(report,indent=2)+'\n')
print('COMPLETE',sum(len(f['files']) for f in report['folders']),'PCM24 files',flush=True)
