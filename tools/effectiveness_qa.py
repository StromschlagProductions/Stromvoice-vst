"""Offline, level-matched macro efficacy and calibration tests. No human listening claim.
Usage: python tools/effectiveness_qa.py CORPUS_DIR RENDER_EXE OUTPUT_DIR
Dependencies in requirements-qa.txt. Public corpus attribution is retained in every example package.
"""
import hashlib
import json
import pathlib
import subprocess
import sys
import numpy as np
import pyloudnorm as pyln
import soundfile as sf
from scipy.signal import resample_poly, welch, butter, sosfilt
from pystoi import stoi

corpus, render, output = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]).resolve(), pathlib.Path(sys.argv[3])
output.mkdir(parents=True, exist_ok=True)
speakers = ['6930', '1320', '260', '5639']
report = {'model': 2, 'source': 'https://www.openslr.org/12', 'license': 'CC BY 4.0', 'attribution': 'LibriSpeech, Vassil Panayotov, Daniel Povey et al.; derived from LibriVox audiobooks', 'human_listening_test': False, 'cases': [], 'level_tests': [], 'noise_tests': [], 'spectral_nonlinearity': []}


def run(x, sr, name, macros, profile='learn'):
    inp, outp, metrics = (output / (name + suffix) for suffix in ['-input.f32', '-output.f32', '.json'])
    np.asarray(x, dtype='<f4').tofile(inp)
    subprocess.run([str(render), str(inp), str(outp), str(sr)] + list(map(str, macros)) + [str(profile), str(metrics)], check=True)
    y = np.fromfile(outp, dtype='<f4').astype(float)
    assert len(y) == len(x) and np.isfinite(y).all(), name
    data = json.loads(metrics.read_text())
    inp.unlink(); outp.unlink()
    return y, data, pathlib.Path(str(metrics) + '.profile')


def rms_frames(x, sr):
    size = int(sr * .02); n = len(x) // size
    return np.sqrt(np.mean(np.square(x[:n * size].reshape(n, size)), axis=1) + 1e-24)


def measures(x, y, baseline, sr):
    # Ignore initialization at the start; all streams retain their original sample positions.
    start = int(sr * 1.0); x, y, baseline = x[start:], y[start:], baseline[start:]
    meter = pyln.Meter(sr); lx, ly = meter.integrated_loudness(baseline), meter.integrated_loudness(y)
    match = lx - ly; matched = y * 10 ** (match / 20)
    for _ in range(6):
        correction = lx - meter.integrated_loudness(matched)
        if abs(correction) < .005: break
        match += correction; matched *= 10 ** (correction / 20)
    f, px = welch(baseline, sr, nperseg=8192); _, py = welch(matched, sr, nperseg=8192)
    # Evaluate only genuinely occupied speech bands; no apparent improvement from boosting absent energy.
    sel = (f >= 120) & (f <= min(7500, sr * .45)) & (px > max(px) * 1e-5)
    difference = 10 * np.log10(np.maximum(py[sel], 1e-24) / np.maximum(px[sel], 1e-24))
    spectral_shape = float(np.sqrt(np.mean(difference ** 2)))
    rx, ry = rms_frames(baseline, sr), rms_frames(matched, sr)
    active = rx > max(np.quantile(rx, .7) * .15, 1e-8)
    dx, dy = 20 * np.log10(rx[active]), 20 * np.log10(ry[active])
    dynamic_before = float(np.quantile(dx, .95) - np.quantile(dx, .10))
    dynamic_after = float(np.quantile(dy, .95) - np.quantile(dy, .10))
    # 99.9th percentile crest is resistant to isolated uncatchable zero-lookahead transients.
    crest_before = float(20 * np.log10(np.quantile(abs(baseline), .999) / np.sqrt(np.mean(baseline ** 2))))
    crest_after = float(20 * np.log10(np.quantile(abs(matched), .999) / np.sqrt(np.mean(matched ** 2))))
    return {'baseline_lufs': float(lx), 'processed_lufs': float(ly), 'match_db': float(match), 'shape_rms_db': spectral_shape, 'active_dynamic_before_db': dynamic_before, 'active_dynamic_after_db': dynamic_after, 'active_dynamic_reduction_db': dynamic_before - dynamic_after, 'robust_crest_reduction_db': crest_before - crest_after, 'output_peak_dbfs': float(20 * np.log10(max(abs(y)) + 1e-24))}


for speaker in speakers:
    files = sorted(corpus.glob(speaker + '/**/*.flac'))[:6]
    assert len(files) == 6
    source = []; clips = []
    for path in files:
        x, rate = sf.read(path, dtype='float64'); assert rate == 16000 and x.ndim == 1
        clips.append(x); source.append({'file': path.name, 'sha256': hashlib.sha256(path.read_bytes()).hexdigest()})
    original16 = np.concatenate(clips)
    for sr in [44100, 48000]:
        x = resample_poly(original16, sr // np.gcd(sr, 16000), 16000 // np.gcd(sr, 16000))
        learned_output, learn, profile = run(x, sr, f'{speaker}-{sr}-learn', [0, 0, 0])
        assert learn['learn_status'] == 2
        c = learn['calibration']; assert 85 <= c['hp'] <= 100 and -110 < c['comp'] < 12
        baseline, bm, _ = run(x, sr, f'{speaker}-{sr}-baseline', [0, 0, 0], profile)
        case = {'speaker': speaker, 'sample_rate': sr, 'sources': source, 'seconds': len(x) / sr, 'calibration': c, 'macros': []}
        outputs = {}
        for macro_index, macro_name in enumerate(['clean', 'enhance', 'dynamics']):
            previous_gr = -1
            for percent in [0, 25, 50, 75, 100]:
                values = [0, 0, 0]; values[macro_index] = percent
                y, data, _ = run(x, sr, f'{speaker}-{sr}-{macro_name}-{percent}', values, profile)
                measured = measures(x, y, baseline, sr)
                measured.update({'macro': macro_name, 'percent': percent, 'gain_reduction': data['gain_reduction']})
                case['macros'].append(measured)
                if macro_name == 'dynamics':
                    gr = data['gain_reduction'][1]['mean']; assert gr >= previous_gr - .1
                    previous_gr = gr
                    if percent == 50:
                        assert gr > 1.8 and measured['active_dynamic_reduction_db'] > .75, (speaker, sr, measured)
                    if percent == 100:
                        assert gr > 4.5 and measured['active_dynamic_reduction_db'] > 1.5, (speaker, sr, measured)
                if macro_name == 'enhance' and percent == 50: assert measured['shape_rms_db'] > .8, (speaker, sr, measured)
                if macro_name == 'enhance' and percent == 100: assert measured['shape_rms_db'] > 1.5, (speaker, sr, measured)
                if sr == 48000 and macro_name in ['enhance', 'dynamics'] and percent in [50, 100]: outputs[f'{macro_name.upper()}-{percent}'] = y
        if sr == 48000:
            combined, data, _ = run(x, sr, f'{speaker}-{sr}-combined', [35, 60, 55], profile)
            outputs['COMBINED'] = combined
            folder = output / 'examples' / speaker; folder.mkdir(parents=True, exist_ok=True)
            # Same 12-second excerpt for every variant. Original is included, not just low-cut baseline.
            a, b = sr, min(len(x), sr * 13); reference = x[a:b]; meter = pyln.Meter(sr); ref_lufs = meter.integrated_loudness(reference)
            adjustments = {name: ref_lufs - meter.integrated_loudness(y[a:b]) for name, y in outputs.items()}
            peak = max([max(abs(reference))] + [max(abs(y[a:b])) * max(1, 10 ** (adjustments[name] / 20)) for name, y in outputs.items()])
            headroom_db = min(0.0, -2.0 - 20 * np.log10(max(peak, 1e-12)))
            common_gain = 10 ** (headroom_db / 20); case['example_common_headroom_db'] = float(headroom_db)
            sf.write(folder / '00-ORIGINAL.wav', reference * common_gain, sr, subtype='PCM_24')
            actual_original, _ = sf.read(folder / '00-ORIGINAL.wav'); target_lufs = meter.integrated_loudness(actual_original)
            for i, (name, y) in enumerate(outputs.items(), 1):
                excerpt = y[a:b]; adjustment = adjustments[name]
                sf.write(folder / f'{i:02}-{name}.wav', excerpt * common_gain, sr, subtype='PCM_24')
                for _ in range(8):
                    matched_excerpt = excerpt * common_gain * 10 ** (adjustment / 20)
                    assert max(abs(matched_excerpt)) < .98, (speaker, name, 'export headroom')
                    sf.write(folder / f'{i:02}-{name}-MATCHED.wav', matched_excerpt, sr, subtype='PCM_24')
                    reread, _ = sf.read(folder / f'{i:02}-{name}-MATCHED.wav')
                    difference = target_lufs - meter.integrated_loudness(reread)
                    if abs(difference) < .01: break
                    adjustment += difference
                assert abs(meter.integrated_loudness(reread) - target_lufs) < .02, (speaker, name, difference)
                score = float(stoi(reference, reread, sr, extended=False))
                case.setdefault('examples', []).append({'variant': name, 'match_db': float(adjustment), 'stoi_reference_similarity': score, 'seconds': len(reference) / sr, 'common_headroom_db': float(headroom_db)})
                assert score > .86, (speaker, name, score)
            # The same recording at three input levels must cause comparable GR after separate LEARN.
            for attenuation in [-24, -12, 0]:
                quiet = x * 10 ** (attenuation / 20)
                _, learned, quiet_profile = run(quiet, sr, f'{speaker}-level-{attenuation}-learn', [0, 0, 0])
                _, dynamics, _ = run(quiet, sr, f'{speaker}-level-{attenuation}-D50', [0, 0, 50], quiet_profile)
                report['level_tests'].append({'speaker': speaker, 'attenuation_db': attenuation, 'compressor_threshold_dbfs': learned['calibration']['comp'], 'rms50_dbfs': learned['calibration']['rms50'], 'low_cut_hz': learned['calibration']['hp'], 'dynamics50_mean_gr_db': dynamics['gain_reduction'][1]['mean']})
            # Explicit synthetic fan/room contamination of real speech; no claim of simultaneous denoising.
            # Known 800ms pauses distinguish useful noise attenuation from cutting short breath gaps.
            noise_source = np.concatenate([np.concatenate([resample_poly(c, 3, 1), np.zeros(int(sr * .8))]) for c in clips])
            rng = np.random.default_rng(42); white = rng.normal(size=len(noise_source)); fan = sosfilt(butter(2, 650, fs=sr, output='sos'), white)
            fan *= np.sqrt(np.mean(x ** 2)) * .07 / np.sqrt(np.mean(fan ** 2))
            noisy = noise_source + fan + .003 * np.sin(2 * np.pi * 35 * np.arange(len(noise_source)) / sr)
            _, nl, npf = run(noisy, sr, f'{speaker}-fan-learn', [0, 0, 0])
            nr = []; frame_input = rms_frames(noise_source, sr); pause = frame_input < 1e-10
            for percent in [0, 25, 50, 75, 100]:
                y, nd, _ = run(noisy, sr, f'{speaker}-fan-CLEAN-{percent}', [percent, 0, 0], npf)
                frame_output = rms_frames(y, sr)
                nr.append({'percent': percent, 'pause_rms_dbfs': float(20 * np.log10(np.sqrt(np.mean(frame_output[pause] ** 2)) + 1e-24)), 'mean_expander_gr_db': nd['gain_reduction'][0]['mean'], 'maximum_expander_gr_db': nd['gain_reduction'][0]['max']})
            assert nr[-1]['pause_rms_dbfs'] < nr[0]['pause_rms_dbfs'] - 2, (speaker, nr)
            report['noise_tests'].append({'speaker': speaker, 'calibration': nl['calibration'], 'synthetic_contamination': '650Hz lowpass fan noise +35Hz rumble; 800ms known pauses inserted between clips', 'clean': nr})
        report['cases'].append(case)
        (output / 'effectiveness-results.json').write_text(json.dumps(report, indent=2) + '\n')
        print('Completed real speech macro matrix:', speaker, sr, flush=True)

for speaker in speakers:
    tests = [t for t in report['level_tests'] if t['speaker'] == speaker]
    assert max(t['dynamics50_mean_gr_db'] for t in tests) - min(t['dynamics50_mean_gr_db'] for t in tests) < .5, tests
    thresholds = [t['compressor_threshold_dbfs'] - t['attenuation_db'] for t in tests]
    assert max(thresholds) - min(thresholds) < .5, tests
# Steady two-tone tests at both primary rates: no optional nonlinear saturation/harmonic stage.
for sr in [44100, 48000]:
    t = np.arange(sr * 4) / sr
    x = .04 * np.sin(2 * np.pi * 7000 * t) + .04 * np.sin(2 * np.pi * 11000 * t)
    for label, macro in [('ENHANCE100', [0, 100, 0]), ('ALL100', [100, 100, 100])]:
        y, _, _ = run(x, sr, f'{label}-{sr}-imd', macro, 'factory')
        z = y[-sr * 2:]; spectrum = np.fft.rfft(z); power = abs(spectrum) ** 2
        freq = np.fft.rfftfreq(len(z), 1 / sr); allowed = (abs(freq - 7000) < 1) | (abs(freq - 11000) < 1)
        residual = float(10 * np.log10(np.sum(power[~allowed]) / max(1e-24, np.sum(power[allowed]))))
        report['spectral_nonlinearity'].append({'sample_rate': sr, 'mode': label, 'two_tone_residual_dbc': residual})
        assert residual < -38, (sr, label, residual)
(output / 'effectiveness-results.json').write_text(json.dumps(report, indent=2) + '\n')
(output / 'ATTRIBUTION.txt').write_text('LibriSpeech / OpenSLR SLR12 – https://www.openslr.org/12\nCC BY 4.0: https://creativecommons.org/licenses/by/4.0/\nVassil Panayotov, Daniel Povey et al.; derived from LibriVox audiobooks.\nSpeaker IDs 6930, 1320, 260, 5639; source filenames and SHA256 in effectiveness-results.json.\nChanges: 16kHz sources resampled to44.1/48kHz; processed with Stromvoice0.2DEV; 12s excerpts; MATCHED versions adjusted using gated BS.1770 loudness.\nEach speaker example set receives the same fixed headroom attenuation when needed, to keep every PCM24 export below nominal -2dBFS (allowing small iterative loudness-match corrections) without clipping or limiting.\nAll tests are automated; no subjective human listening test is claimed.\nSTOI is reported as intrusive reference similarity, not as proof of better speech understanding in a room or over music.\n')
print('PASS: real-speech macro/level/noise matrix, audio readback and alias/IMD probes', flush=True)
