"""Package the research fallback: six audio archives and complete corresponding source.
Run from a finalized Git checkout after committing reports and measurements.
Usage: python package_research.py LISTENING_DIR PROTECTION_DIR OUTPUT_DIR
Does not repackage or modify any existing plugin binary or release archive.
"""
import hashlib,json,pathlib,subprocess,sys,zipfile
here=pathlib.Path(__file__).resolve().parent;root=here.parents[1]
listening,protection,out=[pathlib.Path(p).resolve() for p in sys.argv[1:4]];out.mkdir(parents=True,exist_ok=True)
manifest=json.loads((here/'BUILDINFO.json').read_text());data=json.loads((listening/'listening-readback.json').read_text())
assert manifest['decision'].startswith('isolated research') and not manifest['new_plugin_parameter']
assert sum(len(f['files']) for f in data['folders'])==262
subprocess.run(['git','diff','--exit-code',manifest['base_commit'],'--','Source','Assets','CMakeLists.txt','VERSION'],cwd=root,check=True)
for rel,digest in manifest['cpp_source_sha256'].items():assert hashlib.sha256((root/rel).read_bytes()).hexdigest()==digest
readme='''Stromvoice De-Reverb R1 DEV – isolierter Forschungsstand, kein Pluginupdate

00-* ist die 0-%-Referenz der zusätzlichen Stufe. Die Prozentwerte sind
Offline-Prototyp-Vergleiche; noch kein neuer Regler im Stromvoice-VST3.
SUSTAIN-BB / SPEECH-GUARD-BB: breitbandige Varianten. MULTIBAND: Gegenvergleich.
In Bürohall-Ordnern beide BB-Varianten bei 25/50/75/100 %; 0 % = Referenz.
MATCHED ist innerhalb eines Unterordners auf dieselbe BS.1770-Lautheit gebracht.
Gleicher Abhörpegel, automatische Lautstärkenkorrektur des Players deaktivieren.
REMOVED-RAW ist Input minus UNMATCHED-Output vor dem Lautheitsabgleich.
Dieser entfernte Anteil ist NICHT separat normalisiert und oft deutlich leiser.
comparison.json enthält Quellhashes, Zeitpositionen, Matching-Gains und Peaks.

Gemeinsamer fester Headroom-Abzug je Ordner; kein Limiter und keine individuelle
Peaknormalisierung. Mono PCM24/48 kHz; reale Quellen haben 16 kHz und Bandbreite bis 8 kHz.
Bei synthetischem Hall gibt es zusätzlich das bekannte trockene Referenzsignal.
REAL-ROOM enthält echte Lautsprecher-/Mikrofonaufnahmen, keine neue Softwarefaltung.
Angehängte Stille nach einer Datei ist nur Wiedergabepuffer.
chain-* (Paket 260): vollständige bisherige 0.3-Kette, nur Zusatzstufe wird verglichen;
CLEAN/ENHANCE/DYNAMICS und Kalibrierung stehen in comparison.json.
PROXIES (Paket 6930): synthetische technische Schutzsignale, keine Personenaufnahmen.

Besonders kritisch: Paket 260 um 1,8–1,95 s sowie critical-quiet-speech in 1320/5639
um 2,5 s. Es gibt weiterhin deutliche Eingriffe in sehr leise Sprache. Deshalb noch
keine Plugin-Integration. Eine subjektive menschliche Hörabnahme wird nicht behauptet.
Bitte Sprache/Natürlichkeit, gehaltene Vokale, S/F/Sch, Atem, Wortenden und Hallfahnen
getrennt beurteilen. Danach praktische Rückmeldung; Entwicklung bleibt gestoppt.

BERICHT.md / TESTPROTOKOLL.md / ATTRIBUTION.md: Entscheidung, Grenzen, Nachweise, Lizenzen.
'''
common={p.name:p for p in [here/'BERICHT.md',here/'TESTPROTOKOLL.md',here/'ATTRIBUTION.md',here/'BUILDINFO.json',here/'fixtures/Apache-2.0.txt',here/'fixtures/BUT-ReverbDB-read_me.txt']}
common['validation/listening-readback.json']=here/'validation/listening-readback.json'
common['validation/matrix.json']=here/'validation/matrix.json'

def archive(path,entries,generated=None):
    with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for name,p in sorted(entries.items()):
            info=zipfile.ZipInfo(name,(2026,12,16,0,0,0));info.external_attr=0o100644<<16
            z.writestr(info,p.read_bytes(),compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
        for name,text in (generated or {}).items():
            info=zipfile.ZipInfo(name,(2026,12,16,0,0,0));info.external_attr=0o100644<<16
            z.writestr(info,text,compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
    with zipfile.ZipFile(path) as z:assert z.testzip() is None
    print(path.name,path.stat().st_size,hashlib.sha256(path.read_bytes()).hexdigest(),flush=True)

groups={sp:[f for f in data['folders'] if f['folder'].startswith(sp+'/')] for sp in ['6930','1320','260','5639']}
rooms=[f for f in data['folders'] if f['folder'].startswith('REAL-ROOM/')];assert len(rooms)==4
groups['Real-Room-A']=rooms[:2];groups['Real-Room-B']=rooms[2:]
count=0
for name,folders in groups.items():
    entries=common.copy()
    for folder in folders:
        for filename,metrics in folder['files'].items():
            rel=folder['folder']+'/'+filename;p=listening/rel
            assert hashlib.sha256(p.read_bytes()).hexdigest()==metrics['sha256'];entries[rel]=p;count+=1
        rel=folder['folder']+'/comparison.json';entries[rel]=listening/rel
    if name=='6930':
        probes=sorted(protection.glob('*.wav'));assert len(probes)==20
        entries.update({'PROXIES/'+p.name:p for p in probes});entries['PROXIES/results.json']=protection/'results.json'
    archive(out/f'Stromvoice-DeReverb-R1-{name}.zip',entries,{'README.txt':readme})
assert count==262

commit=subprocess.check_output(['git','rev-parse','HEAD'],cwd=root,text=True).strip()
tracked=subprocess.check_output(['git','ls-files','-z'],cwd=root).split(b'\0')
entries={n.decode():root/n.decode() for n in tracked if n and not n.decode().startswith('downloads/')}
juce=root/'third_party/JUCE';sources=[p for p in juce.rglob('*') if p.is_file() and '.git' not in p.parts]
assert len(sources)==4258,'Complete pinned JUCE checkout required for full source packaging'
entries.update({p.relative_to(root).as_posix():p for p in sources})
archive(out/'Stromvoice-DeReverb-R1-Source.zip',entries,{'SOURCE-COMMIT.txt':commit+'\n','RESEARCH-CODE-COMMIT.txt':manifest['tested_code_commit']+'\n'})
paths=sorted(out.glob('Stromvoice-DeReverb-R1-*.zip'));assert len(paths)==7
(out/'SHA256SUMS-DeReverb-R1.txt').write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.name+'\n' for p in paths),encoding='ascii')
