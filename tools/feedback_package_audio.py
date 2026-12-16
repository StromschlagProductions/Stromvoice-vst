"""Usage: QA_ROOT OUTPUT. Curate v0.5 listening evidence with per-file hashes/readback.
This only packages existing renders; does not change, normalize or fabricate audio.
"""
import pathlib,sys,zipfile,json,hashlib
import numpy as np,soundfile as sf,pyloudnorm as pyln
root=pathlib.Path(__file__).resolve().parents[1];qa,out=map(lambda p:pathlib.Path(p).resolve(),sys.argv[1:3]);out.mkdir(parents=True,exist_ok=True)
common=[]
for folder in [root/'research/feedback-0.5/sources',root/'research/dereverb/fixtures']:
 for p in folder.rglob('*'):
  if p.is_file() and (folder.name=='sources' or p.name in ['Apache-2.0.txt','BUT-ReverbDB-read_me.txt','CC-BY-4.0.txt']):common.append((str(p.relative_to(root)),p))
for p in [root/'docs/WIRKSAMKEIT.md',root/'docs/TECHNIK.md',root/'LICENSE',root/'THIRD_PARTY.md',root/'research/feedback-0.5/README.md']:
 common.append((str(p.relative_to(root)),p))
reports=[(str(p.relative_to(root)),p) for p in (root/'docs/validation/0.5').glob('*.json') if p.name!='audio-readback.json']
sets={}
sets['Echo31']=[(str(p.relative_to(qa/'rooms-verified/audio')),p) for p in (qa/'rooms-verified/audio').glob('*-echo31/*.wav')]
sets['Echo65']=[(str(p.relative_to(qa/'rooms-verified/audio')),p) for p in (qa/'rooms-verified/audio').glob('*-echo65/*.wav')]
sets['DeEsser']=[(str(p.relative_to(qa/'hifi-verified/audio')),p) for p in (qa/'hifi-verified/audio').glob('*/*.wav')]
sets['Clean']=[(str(p.relative_to(qa/'clean-real-verified/audio')),p) for p in (qa/'clean-real-verified/audio').glob('*/*.wav')]
sets['Voice']=[(str(p.relative_to(qa/'practical-verified/examples')),p) for p in (qa/'practical-verified/examples').glob('*/VOICE/*MATCHED.wav')]
sets['Limits']=[('fixed-room-'+str(p.relative_to(qa/'rooms-verified/audio')),p) for p in (qa/'rooms-verified/audio').glob('6930-*/*.wav') if not any(k in str(p.parent) for k in ['echo31','echo65']) and ('100' in p.name or p.name.startswith('00-') or 'REFERENCE' in p.name or 'REMOVED' in p.name)]
sets['Limits'] += [('changed-room-'+str(p.relative_to(qa/'extra-verified/audio')),p) for p in (qa/'extra-verified/audio').rglob('*.wav') if 'fullchain' not in str(p.parent)]
sets['Limits'] += [('rejected-continuous/'+p.name,p) for p in (qa/'echo').glob('6930-dry-*.wav')]
sets['Chain']=[(str(p.relative_to(qa/'extra-verified/audio')),p) for p in (qa/'extra-verified/audio').glob('*-fullchain/*.wav')]
readback=[]
for label,files in sets.items():
 assert files,label
 records=[]
 for name,p in sorted(files):
  x,sr=sf.read(p);assert x.ndim==1 and len(x)>sr*.4 and np.isfinite(x).all() and max(abs(x))<1
  records.append({'file':name,'sha256':hashlib.sha256(p.read_bytes()).hexdigest(),'sample_rate':sr,'samples':len(x),'subtype':sf.info(p).subtype,'peak_dbfs':float(20*np.log10(max(1e-30,max(abs(x))))),'lufs':float(pyln.Meter(sr).integrated_loudness(x)) if max(abs(x))>0 else None})
 note='''Stromvoice v0.5 DEV · Hörabnahme offen\n\n0/25/50/75/100 sind Makrowerte, keine Zeitpositionen. Alte/neue Versionen sind benannt.\nNormale Tracks sind pro Vergleichsgruppe offline lautheitsangepasst; gemeinsamer Headroom.\nREMOVED/RAW sind unnormalisierte Differenzen mit demselben Gruppen-Headroom. Zunächst leise abhören.\nMessungen der unveränderten Renderpegel und Sprachlautheit getrennt von Spitzenpegeln in docs/validation/0.5.\n0% ist die Low-Cut-/übrige Stromvoice-Kette, kein globaler Bypass.\nEcho31/65: feste einzelne synthetische Reflexion, anderes Audiomaterial als beim LEARN. Keine allgemeine Halllösung.\nLimits: ungelöste kurze/diffuse Räume, reales Raum-Replay ohne trockene Referenz und absichtlich falsche/veraltete Profile.\nrejected-continuous ist ein verworfener Forschungsprototyp, nicht die Plugin-Version.\nCLEAN: reale Sprachquellen mit künstlichem Rauschen, leiser werdenden Enden und ausdrücklich synthetischem Atem-Proxy.\nDeEsser: LibriTTS24-kHz-Quellen; EQ / DEESS / BOTH sind interne Vergleichsmodi ohne zusätzliche Hostregler.\nVoice: bestehende Klang-/DYNAMICS-Sweeps; Chain: gesamte Kette v0.4/v0.5.\nEs wurde keine manuelle Hör-, Lispel-, Pump- oder konkrete Kundenfall-Abnahme behauptet.\nDie konkrete Auftraggeberaufnahme fehlt. Klangliche Freigabe durch den Auftraggeber; anschließend Entwicklungsstopp.\n\nQuellen/Hashes/Lizenzen/Änderungen in research/feedback-0.5/sources und README.md.\nLibriSpeech/LibriTTS CC BY4.0; BUT ReverbDB zusätzlich Apache2.0.\n'''
 archive=out/f'Stromvoice-0.5-DEV-Hoervergleich-{label}.zip'
 with zipfile.ZipFile(archive,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
  for name,p in sorted(files+common+reports):z.write(p,name)
  z.writestr('BITTE-LESEN.txt',note);z.writestr('AUDIO-MANIFEST.json',json.dumps(records,indent=2,allow_nan=False)+'\n')
 with zipfile.ZipFile(archive) as z:assert z.testzip() is None
 assert archive.stat().st_size<99_000_000,(label,archive.stat().st_size)
 readback.append({'archive':archive.name,'bytes':archive.stat().st_size,'files':records});print(archive.name,archive.stat().st_size,len(files),flush=True)
(root/'docs/validation/0.5/audio-readback.json').write_text(json.dumps(readback,indent=2,allow_nan=False)+'\n')
