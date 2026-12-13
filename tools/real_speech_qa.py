"""Offline corpus check. pip install numpy scipy soundfile pyloudnorm.
Usage: python tools/real_speech_qa.py CORPUS_DIR RENDER_EXE OUTPUT_DIR
Only the offline harness reads/writes audio. The plug-in never records speech.
"""
import hashlib
import json
import pathlib
import subprocess
import sys
import numpy as np
import pyloudnorm as pyln
import soundfile as sf
from scipy.signal import resample_poly

corpus, render, output = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]).resolve(), pathlib.Path(sys.argv[3])
output.mkdir(parents=True, exist_ok=True)
report = {"source": "https://www.openslr.org/12", "license": "CC BY 4.0", "attribution": "LibriSpeech, Vassil Panayotov, Daniel Povey et al., derived from LibriVox audiobooks", "rate": 48000, "listening_test": False, "speakers": []}
for speaker in ['6930', '1320']:
    files = sorted(corpus.glob(speaker + '/**/*.flac'))
    if len(files) < 6:
        raise SystemExit('Six source clips required for speaker ' + speaker)
    clips, sources = [], []
    for path in files[:6]:
        x, sr = sf.read(path, dtype='float64')
        assert sr == 16000 and x.ndim == 1
        clips.append(resample_poly(x, 3, 1))
        sources.append({"file": path.name, "sha256": hashlib.sha256(path.read_bytes()).hexdigest()})
    x = np.concatenate(clips)
    inp, outp = output / (speaker + '-input.f32'), output / (speaker + '-processed.f32')
    x.astype('<f4').tofile(inp)
    metrics = json.loads(subprocess.check_output([str(render), str(inp), str(outp), '48000'], text=True))
    y = np.fromfile(outp, dtype='<f4').astype(float)
    assert np.isfinite(y).all() and len(x) == len(y)
    assert metrics['learn_status'] == 2, 'Natural speech calibration failed: ' + speaker
    # Compare only the part after the 25s calibration and 1s coefficient settling.
    start = 26 * 48000
    meter = pyln.Meter(48000)
    before = meter.integrated_loudness(x[start:])
    after = meter.integrated_loudness(y[start:])
    adjustment = before - after
    matched = y * 10 ** (adjustment / 20)
    matched_lufs = meter.integrated_loudness(matched[start:])
    assert abs(matched_lufs - before) < .02
    sf.write(output / (speaker + '-A-original.wav'), x[start:], 48000, subtype='PCM_24')
    sf.write(output / (speaker + '-B-processed-loudness-matched.wav'), matched[start:], 48000, subtype='PCM_24')
    metrics.update({"speaker": speaker, "sources": sources, "before_lufs": before, "processed_lufs": after, "match_db": adjustment, "matched_lufs": matched_lufs, "input_peak_dbfs": float(20*np.log10(max(abs(x)))), "output_peak_dbfs": float(20*np.log10(max(abs(y)))), "comparison_seconds": len(x[start:])/48000})
    report['speakers'].append(metrics)
    inp.unlink()
    outp.unlink()
(output / 'real-speech-results.json').write_text(json.dumps(report, indent=2) + '\n')
(output / 'ATTRIBUTION.txt').write_text('LibriSpeech ASR corpus, OpenSLR SLR12\nhttps://www.openslr.org/12\nhttps://www.openslr.org/resources/12/test-clean.tar.gz\nCC BY 4.0: https://creativecommons.org/licenses/by/4.0/\nVassil Panayotov, Daniel Povey et al.; derived from LibriVox audiobooks.\nSpeaker IDs 6930 and 1320, source clip IDs and hashes in real-speech-results.json.\nChanges: resampled 16 to 48 kHz, concatenated, excerpted after calibration; B additionally processed by Stromvoice and matched to A using gated BS.1770 integrated loudness (pyloudnorm).\nNo human listening test is claimed.\n')
print(json.dumps(report, indent=2))
