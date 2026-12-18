"""Stromvoice v0.7 quantitative checks: real voices, macro sweeps, speech/pause/peak separation.
Usage: python tools/practical_qa.py CORPUS_DIR RENDER_EXE OUTPUT_DIR [48000]
No human listening or semantic phoneme annotation is claimed.
"""
import hashlib,json,pathlib,subprocess,sys
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
from scipy.signal import resample_poly,butter,sosfilt
corpus,exe,out=pathlib.Path(sys.argv[1]),pathlib.Path(sys.argv[2]).resolve(),pathlib.Path(sys.argv[3]);out.mkdir(parents=True,exist_ok=True)
rates=[int(sys.argv[4])] if len(sys.argv)>4 else [44100,48000]
speakers=['6930','1320','260','5639']; percentages=[0,25,50,75,100]
report={'version':'0.7.0','model':6,'human_listening_test':False,'source':'https://www.openslr.org/12','license':'CC BY4.0','cases':[],'levels':[],'clean':[],'sibilance':[],'method':{'speech_level':'K-weighted energy on the same reference-selected active20ms frames, dBKFS; separate from gated whole-file LUFS','peak':'sample dBFS and4x-resampled peak dBTP estimate; no limiter guarantee','sibilance':'independent20ms4–7.8kHz/200Hz–7.8kHz energy masks; compare identical E100EQ with internal diagnostic deess-disabled profile','clean':'real speech plus synthetic fan/rumble, known1.2s pauses,160ms breath-shaped intervals and quiet real utterance endings'}}
fields=None

def run(x,sr,name,macros,profile='learn',diagnostic='both'):
    inp=out/(name+'.input.f32');target=out/(name+'.output.f32');metrics=out/(name+'.json')
    np.asarray(x,'<f4').tofile(inp)
    subprocess.run([str(exe),str(inp),str(target),str(sr),*map(str,macros),str(profile),str(metrics),'0',diagnostic],check=True)
    y=np.fromfile(target,'<f4').astype(float);assert y.shape==x.shape and np.isfinite(y).all(),name
    data=json.loads(metrics.read_text());inp.unlink();target.unlink()
    return y,data,pathlib.Path(str(metrics)+'.profile')

def frames(x,sr):
    n=int(sr*.02);return x[:len(x)//n*n].reshape(-1,n)

def mask_for(x,sr):
    p=np.mean(frames(x,sr)**2,axis=1);return p>max(np.quantile(p,.7)*.01,np.quantile(p,.1)*9,1e-18)

def weighted(x,sr):
    y=x.copy()
    for f in pyln.Meter(sr)._filters.values():y=f.apply_filter(y)
    return np.mean(frames(y,sr)**2,axis=1)

def measure(x,y,sr,mask=None):
    if mask is None:mask=mask_for(x,sr)
    px,py=weighted(x,sr),weighted(y,sr)
    speech=lambda p:float(-.691+10*np.log10(max(1e-24,np.mean(p[mask]))))
    rx=np.mean(frames(x,sr)**2,axis=1)[mask];ry=np.mean(frames(y,sr)**2,axis=1)[mask]
    dr=lambda p:float(10*np.log10(np.quantile(p,.95)/max(1e-24,np.quantile(p,.1))))
    return {'lufs':float(pyln.Meter(sr).integrated_loudness(y)),'speech_dbkfs':speech(py),'speech_change_db':speech(py)-speech(px),'sample_peak_dbfs':float(20*np.log10(max(1e-24,max(abs(y))))),'peak4x_dbtp_estimate':float(20*np.log10(max(1e-24,max(abs(resample_poly(y,4,1)))))),'active_range_db':dr(ry),'active_range_change_db':dr(ry)-dr(rx)}

def profile_file(values,name):
    path=out/(name+'.profile');path.write_text(''.join(f'{v:.17g}\n' for v in values.values()));return path

def export(folder,reference,variants,sr):
    folder.mkdir(parents=True,exist_ok=True);meter=pyln.Meter(sr)
    target=meter.integrated_loudness(reference)
    adjust={k:target-meter.integrated_loudness(y) for k,y in variants.items()}
    peak=max([max(abs(reference))]+[max(abs(y))*max(1,10**(adjust[k]/20)) for k,y in variants.items()])
    headroom=min(0.,-3-20*np.log10(max(peak,1e-12)));g=10**(headroom/20)
    sf.write(folder/'00-ORIGINAL.wav',reference*g,sr,subtype='PCM_24');a,_=sf.read(folder/'00-ORIGINAL.wav');target=meter.integrated_loudness(a)
    checks=[]
    for i,(name,y) in enumerate(variants.items(),1):
        sf.write(folder/f'{i:02}-{name}.wav',y*g,sr,subtype='PCM_24');delta=adjust[name]
        for _ in range(12):
            v=y*g*10**(delta/20);assert max(abs(v))<.98
            sf.write(folder/f'{i:02}-{name}-MATCHED.wav',v,sr,subtype='PCM_24')
            z,_=sf.read(folder/f'{i:02}-{name}-MATCHED.wav');error=target-meter.integrated_loudness(z)
            if abs(error)<.01:break
            delta+=error
        assert abs(error)<.02,(folder,name,error)
        checks.append({'variant':name,'match_db':float(delta),'match_error_lu':float(-error),'headroom_db':float(headroom)})
    return checks

for speaker in speakers:
    files=sorted((corpus/speaker).glob('**/*.flac'))[:6];assert len(files)==6
    clips=[sf.read(p)[0] for p in files];original=np.concatenate(clips)
    sources=[{'name':p.name,'sha256':hashlib.sha256(p.read_bytes()).hexdigest()} for p in files]
    for sr in rates:
        x=resample_poly(original,sr//np.gcd(sr,16000),16000//np.gcd(sr,16000))
        base,learn,pf=run(x,sr,f'{speaker}-{sr}-learn',[0,0,0]);assert learn['learn_status']==2
        mask=mask_for(base,sr);case={'speaker':speaker,'sample_rate':sr,'seconds':len(x)/sr,'sources':sources,'calibration':learn['calibration'],'macros':[]}
        results={}
        for stage,macro in enumerate(['clean','enhance','dynamics']):
            for percent in percentages:
                params=[0,0,0];params[stage]=percent
                y,data,_=run(x,sr,f'{speaker}-{sr}-{macro}-{percent}',params,pf)
                m=measure(base,y,sr,mask);m.update({'macro':macro,'percent':percent,'gain_reduction':data['gain_reduction']});case['macros'].append(m)
                if macro=='dynamics':
                    # Full recording extends beyond25s LEARN; report held-out variation rather than normalize it live.
                    assert abs(m['speech_change_db'])<2.6,(speaker,sr,percent,m)
                    if percent==100:assert data['gain_reduction'][1]['mean']>4 and m['active_range_change_db']<-.7
                if sr==48000 and macro in ['enhance','dynamics'] and percent>0:results[f'{macro.upper()}-{percent}']=y
        report['cases'].append(case)
        print('PASS macro matrix',speaker,sr,flush=True)
        if sr==48000:
            # Identical EQ with de-esser disabled is a diagnostic reference, no extra plugin control.
            reference_profile=learn['calibration'].copy();reference_profile['deess']=10
            disabled=profile_file(reference_profile,f'{speaker}-deess-diagnostic-off')
            eqonly,_,_=run(x,sr,f'{speaker}-E100-DEESS-OFF',[0,100,0],disabled,'eq')
            actual=results['ENHANCE-100']
            hf=lambda z:sosfilt(butter(3,[4000,7800],fs=sr,btype='bandpass',output='sos'),z)
            hf0=np.mean(frames(hf(eqonly),sr)**2,axis=1);hf1=np.mean(frames(hf(actual),sr)**2,axis=1)
            full=np.mean(frames(eqonly,sr)**2,axis=1);ratio=hf0/np.maximum(full,1e-24)
            sib=mask&(ratio>max(.18,np.quantile(ratio[mask],.80)))&(hf0>np.quantile(hf0[mask],.5))
            vowel=mask&(ratio<np.quantile(ratio[mask],.35));assert np.sum(sib)>10
            attenuation=float(10*np.log10(np.sum(hf1[sib])/np.sum(hf0[sib])))
            body0=np.mean(frames(eqonly,sr)**2,axis=1);body1=np.mean(frames(actual,sr)**2,axis=1)
            vowel_change=float(10*np.log10(np.sum(body1[vowel])/np.sum(body0[vowel])))
            assert attenuation<-1.0,(speaker,'insufficient real sibilance attenuation',attenuation)
            assert vowel_change>-.8,(speaker,'unnecessary vowel darkening',vowel_change)
            report['sibilance'].append({'speaker':speaker,'detector_hz':learn['calibration']['deessHz'],'threshold_dbfs':learn['calibration']['deess'],'ratio_threshold':learn['calibration']['deessRatio'],'independent_sibilant_frames':int(np.sum(sib)),'sibilant_hf_change_db':attenuation,'vowel_broadband_change_db':vowel_change})
            entry=report['sibilance'][-1];entry['macro_sweep']=[]
            for percent in percentages:
                if percent==0:
                    entry['macro_sweep'].append({'enhance':0,'sibilant_hf_change_db':0.0,'vowel_change_db':0.0});continue
                if percent==100:qref,qactual=eqonly,actual
                else:
                    qref,_,_=run(x,sr,f'{speaker}-E{percent}-DEESS-OFF',[0,percent,0],disabled,'eq')
                    qactual=results[f'ENHANCE-{percent}']
                h0=np.mean(frames(hf(qref),sr)**2,axis=1);h1=np.mean(frames(hf(qactual),sr)**2,axis=1)
                b0=np.mean(frames(qref,sr)**2,axis=1);b1=np.mean(frames(qactual,sr)**2,axis=1)
                entry['macro_sweep'].append({'enhance':percent,'sibilant_hf_change_db':float(10*np.log10(np.sum(h1[sib])/np.sum(h0[sib]))),'vowel_change_db':float(10*np.log10(np.sum(b1[vowel])/np.sum(b0[vowel])))})

            # Known pauses and real quiet endings; synthetic breathing proxy is labelled explicitly.
            parts=[];pauses=[];breaths=[];tails=[];cursor=0
            rng=np.random.default_rng(42)
            for clip in clips:
                v=resample_poly(clip,3,1)
                # last genuinely active500ms becomes a quiet sentence ending, with a100ms fade.
                vf=np.mean(frames(v,sr)**2,axis=1);active=np.flatnonzero(vf>max(vf)*.003)
                end=min(len(v),int((active[-1]+1)*sr*.02));start=max(0,end-int(sr*.5));v=v.copy()
                v[start:end]*=np.linspace(1,10**(-12/20),end-start)
                tails.append((cursor+start,cursor+end));v=v[:min(len(v),end+int(sr*.05))];parts.append(v);cursor+=len(v)
                breath=sosfilt(butter(2,[600,4000],fs=sr,btype='bandpass',output='sos'),rng.normal(size=int(sr*.16)))
                breath*=.001/np.sqrt(np.mean(breath**2));breath*=np.sin(np.linspace(0,np.pi,len(breath)))
                breaths.append((cursor,cursor+len(breath)));parts.append(breath);cursor+=len(breath)
                pauses.append((cursor,cursor+int(sr*1.2)));parts.append(np.zeros(int(sr*1.2)));cursor+=int(sr*1.2)
            source=np.concatenate(parts);fan=sosfilt(butter(2,650,fs=sr,output='sos'),rng.normal(size=len(source)))
            fan*=np.sqrt(np.mean(x*x))*.035/np.sqrt(np.mean(fan*fan));noisy=source+fan+.002*np.sin(2*np.pi*35*np.arange(len(source))/sr)
            cleanbase,nl,npf=run(noisy,sr,f'{speaker}-noise-learn',[0,0,0]);clean_case={'speaker':speaker,'calibration':nl['calibration'],'variants':[]};clean_outputs={}
            pause_idx=np.concatenate([np.arange(a+int(sr*.85),b) for a,b in pauses])
            # Breath proxy may follow natural source silence; report both retained and affected intervals.
            tail_idx=np.concatenate([np.arange(a,b) for a,b in tails]);breath_idx=np.concatenate([np.arange(a,b) for a,b in breaths])
            for percent in percentages:
                y,data,_=run(noisy,sr,f'{speaker}-noisy-CLEAN-{percent}',[percent,0,0],npf);clean_outputs[f'CLEAN-{percent}']=y
                ratio_db=lambda idx:float(10*np.log10(np.mean(y[idx]**2)/max(1e-24,np.mean(cleanbase[idx]**2))))
                m=measure(cleanbase,y,sr);m.update({'percent':percent,'established_pause_change_db':ratio_db(pause_idx),'quiet_real_ending_change_db':ratio_db(tail_idx),'synthetic_breath_change_db':ratio_db(breath_idx),'gain_reduction':data['gain_reduction']});clean_case['variants'].append(m)
                if percent==100:
                    assert m['established_pause_change_db']<-10,(speaker,'established pauses',m)
                    assert m['quiet_real_ending_change_db']>-1.2,(speaker,'quiet endings',m)
            for percent in [50,100]:
                y,data,_=run(noisy,sr,f'{speaker}-noisy-DYNAMICS-{percent}',[0,0,percent],npf)
                pause_change=float(10*np.log10(np.mean(y[pause_idx]**2)/max(1e-24,np.mean(cleanbase[pause_idx]**2))))
                assert pause_change<.5,(speaker,'pause noise boost from makeup',percent,pause_change)
                clean_case.setdefault('dynamics_pause_tests',[]).append({'dynamics':percent,'pause_change_db':pause_change,'gain_reduction':data['gain_reduction']})
            report['clean'].append(clean_case)
            combined,_,_=run(x,sr,f'{speaker}-combined',[35,60,55],pf);results['COMBINED']=combined
            scores=np.convolve(sib.astype(float),np.ones(min(600,len(sib))),mode='valid')
            a=int(np.argmax(scores)*sr*.02);b=a+sr*12
            case['excerpt_start_seconds']=a/sr
            case['examples']=export(out/'examples'/speaker/'VOICE',x[a:b],{'ALL-MACROS-0':base[a:b],**{k:y[a:b] for k,y in results.items()}},sr)
            case['clean_examples']=export(out/'examples'/speaker/'NOISY',noisy[a:b],{'CLEAN-0':cleanbase[a:b],**{k:y[a:b] for k,y in clean_outputs.items() if k!='CLEAN-0'}},sr)
            # Different input levels: all5 macro values, independent calibration each time.
            for attenuation in [-24,-12,0]:
                quiet=x*10**(attenuation/20)
                qbase,ql,qpf=run(quiet,sr,f'{speaker}-level-{attenuation}-learn',[0,0,0]);qm=mask_for(qbase,sr)
                for percent in percentages:
                    y,data,_=run(quiet,sr,f'{speaker}-level-{attenuation}-D{percent}',[0,0,percent],qpf)
                    m=measure(qbase,y,sr,qm);m.update({'speaker':speaker,'attenuation_db':attenuation,'dynamics':percent,'threshold_dbfs':ql['calibration']['comp'],'gain_reduction':data['gain_reduction']});report['levels'].append(m)
            print('PASS levels, sibilance, clean and exports',speaker,flush=True)
        (out/'practical-results.json').write_text(json.dumps(report,indent=2)+'\n')
# Each input attenuation should preserve compression and compensation after separate LEARN.
for speaker in speakers:
    for d in percentages:
        group=[m for m in report['levels'] if m['speaker']==speaker and m['dynamics']==d]
        if group:
            assert np.ptp([m['speech_change_db'] for m in group])<.25,(speaker,d,group)
(out/'practical-results.json').write_text(json.dumps(report,indent=2)+'\n')
print('PASS complete practical QA matrix; no subjective listening claim',flush=True)
