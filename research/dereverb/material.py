"""Deterministic known-reference stimuli; all convolution/resampling is offline."""
import hashlib,json,pathlib
import numpy as np
import soundfile as sf
from scipy.signal import butter,sosfilt,resample_poly

def impulse(kind, sr=48000):
    if kind == 'dry': return np.ones(1), {'kind': 'dry'}
    if kind == 'early':
        h = np.zeros(int(sr*.07)); h[0] = 1
        for ms, g in [(7,.5),(18,-.3),(31,.22)]: h[round(sr*ms/1000)] = g
        return h, {'kind': 'early reflections', 'delays_ms': [7,18,31], 'gains': [.5,-.3,.22]}
    rt, drr = {'small':(.35,6), 'office':(.65,0), 'hall':(1.2,-3)}[kind]
    rng = np.random.default_rng({'small':101, 'office':102, 'hall':103}[kind]); n = int(sr*rt*1.3)
    t = np.arange(n)/sr
    noise = rng.normal(size=n)
    low = sosfilt(butter(2, 2200, fs=sr, output='sos'), noise)
    tail = low*np.exp(-np.log(1000)*t/rt)+(noise-low)*.35*np.exp(-np.log(1000)*t/(rt*.65))
    tail[:int(sr*.012)] = 0
    for ms,g in [(7,.5),(18,-.3),(31,.22)]: tail[round(sr*ms/1000)] += g * np.sqrt(sr*.003)
    tail *= np.sqrt(10**(-drr/10)/np.sum(tail**2)); tail[0] = 1
    return tail, {'kind': 'synthetic diffuse plus early reflections', 'nominal_low_rt60_s':rt,
                  'nominal_high_rt60_s':rt*.65, 'rir_direct_to_reverberant_db':drr,
                  'rir_sha256_f64':hashlib.sha256(tail.astype('<f8').tobytes()).hexdigest()}

def stimulus(corpus, speaker, sr=48000):
    sources=[]
    pinned=json.loads((pathlib.Path(__file__).parent/'fixtures/dry-sources.json').read_text(encoding='utf-8'))
    selected=[s for s in pinned if s['file'].split('/')[0]==speaker]
    paths=[corpus/s['file'] for s in selected];assert len(paths)==2
    for p,s in zip(paths,selected):assert hashlib.sha256(p.read_bytes()).hexdigest()==s['sha256'],str(p)
    chunks = [np.zeros(sr//2)]; ends=[]; cursor=len(chunks[0]); quiet=[]
    for p in paths:
        audio, rate = sf.read(p); assert rate == 16000
        divisor=np.gcd(sr,16000)
        x = resample_poly(audio,sr//divisor,16000//divisor)
        n=sr//50; powers=np.mean(x[:len(x)//n*n].reshape(-1,n)**2,axis=1); active = np.flatnonzero(powers > np.max(powers)*.002)
        end = min(len(x), int((active[-1]+1)*sr*.02)); x = x[:end].copy()
        start = max(0,len(x)-int(sr*.35)); x[start:] *= np.linspace(1.,10**(-12/20),len(x)-start)
        quiet.append((cursor+start,cursor+len(x))); chunks += [x, np.zeros(int(sr*1.1))]
        cursor += len(x); ends.append(cursor); cursor += int(sr*1.1)
        sources.append({'file':p.relative_to(corpus).as_posix(),'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'license':'CC BY4.0','source':'https://www.openslr.org/12/'})
    chunks.append(np.zeros(sr))
    return np.concatenate(chunks), ends, quiet, sources
