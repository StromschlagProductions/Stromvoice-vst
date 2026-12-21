"""Package the unchanged, validated native Windows bundle and corresponding source.
Usage: python tools/package_dev.py ARTIFACT_DIRECTORY OUTPUT_DIRECTORY
Run only after docs/BUILDINFO.json and the validation reports have been finalized.
No release/tag is created by this tool.
"""
import hashlib
import json
import pathlib
import re
import subprocess
import sys
import zipfile

root = pathlib.Path(__file__).resolve().parents[1]
artifact, output = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2]).resolve()
output.mkdir(parents=True, exist_ok=True)
manifest = json.loads((root / 'docs/BUILDINFO.json').read_text(encoding='utf-8'))
subprocess.run(['git', 'diff', '--exit-code', manifest['build_commit'], '--', 'Source', 'Assets', 'CMakeLists.txt', 'VERSION'], cwd=root, check=True)
binaries = list(artifact.rglob('Contents/x86_64-win/Stromvoice.vst3'))
if len(binaries) != 1:
    raise SystemExit('Exactly one Windows x64 VST3 bundle required')
binary = binaries[0]
bundle = binary.parents[2]
assert bundle.name == 'Stromvoice.vst3'
assert binary.read_bytes()[:2] == b'MZ'
assert hashlib.sha256(binary.read_bytes()).hexdigest() == manifest['windows_plugin_sha256']
metadata = json.loads(re.sub(r',\s*([}\]])', r'\1', (bundle / 'Contents/Resources/moduleinfo.json').read_text(encoding='utf-8')))
assert metadata['Name'] == 'Stromvoice' and metadata['Version'] == (root / 'VERSION').read_text().strip()
assert all(c['Name'] == 'Stromvoice' for c in metadata['Classes'])
assert metadata['Factory Info']['Vendor'] == 'Stromschlag Audio'
source_commit = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=root, text=True).strip()


def write_zip(path, entries, generated=None):
    if path.exists():
        raise FileExistsError('Refusing to overwrite an existing DEV package: ' + str(path))
    with zipfile.ZipFile(path, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as archive:
        for name, file in sorted(entries):
            info = zipfile.ZipInfo(name, date_time=(2026, 12, 21, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = (0o100644 << 16)
            archive.writestr(info, file.read_bytes(), compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
        for name, data in (generated or {}).items():
            info = zipfile.ZipInfo(name, date_time=(2026, 12, 21, 0, 0, 0))
            archive.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(path) as archive:
        assert archive.testzip() is None


juce = next(x for x in [root / 'third_party/JUCE', root / 'build/_deps/juce-src'] if (x / 'LICENSE.md').is_file())
common = [(p.name, p) for p in (root / 'README.md', root / 'LICENSE', root / 'THIRD_PARTY.md')]
common += [(p.relative_to(root).as_posix(), p) for p in (root / 'docs').rglob('*') if p.is_file()]
common += [(p.relative_to(root).as_posix(), p) for p in (root / 'Assets').rglob('*') if p.is_file()]
common += [(n, root / n) for n in subprocess.check_output(['git', 'ls-files', 'research/dereverb', 'research/feedback-0.5', 'research/feedback-0.6', 'research/feedback-0.8'], cwd=root, text=True).splitlines()]
common += [('JUCE-LICENSE.md', juce / 'LICENSE.md')]
common += [('ThirdPartyLicenses/JUCE/' + p.relative_to(juce).as_posix(), p)
           for p in juce.rglob('*')
           if p.is_file() and p.name.upper().startswith(('LICENSE', 'COPYING', 'NOTICE'))]
windows = [(f'Stromvoice.vst3/{p.relative_to(bundle).as_posix()}', p) for p in bundle.rglob('*') if p.is_file()]
legal='Stromvoice.vst3/Contents/Resources/Licenses/'
legal_entries=[(legal+'Stromvoice-LICENSE.txt',root/'LICENSE'),(legal+'THIRD_PARTY.md',root/'THIRD_PARTY.md'),
               (legal+'Selawik-OFL.txt',root/'Assets/fonts/OFL.txt'),(legal+'Lucide-ISC.txt',root/'Assets/LUCIDE-LICENSE')]
legal_entries += [(legal+'JUCE/'+p.relative_to(juce).as_posix(),p) for p in juce.rglob('*')
                  if p.is_file() and p.name.upper().startswith(('LICENSE','COPYING','NOTICE'))]
reference='Complete corresponding source, JUCE and licenses: https://github.com/StromschlagProductions/Stromvoice-vst/releases/download/v1.2/Stromvoice-v1.2-Source.zip\nSource repository/tag: https://github.com/StromschlagProductions/Stromvoice-vst/tree/v1.2\n'
write_zip(output/'Stromvoice-v1.2-Windows-x64-VST3.zip',windows+legal_entries,{legal+'Source-Reference.txt':reference})
with zipfile.ZipFile(output/'Stromvoice-v1.2-Windows-x64-VST3.zip') as archive:
    assert {pathlib.PurePosixPath(n).parts[0] for n in archive.namelist()}=={'Stromvoice.vst3'}
    assert all(n.startswith('Stromvoice.vst3/') for n in archive.namelist())
tracked = subprocess.check_output(['git', 'ls-files', '-z'], cwd=root).split(b'\0')
source = [(n.decode(), root / n.decode()) for n in tracked if n and not n.decode().startswith('downloads/')]
assert (juce / 'CMakeLists.txt').is_file()
source += [('third_party/JUCE/' + p.relative_to(juce).as_posix(), p) for p in juce.rglob('*') if p.is_file() and '.git' not in p.parts]
write_zip(output / 'Stromvoice-v1.2-Source.zip', source, {'SOURCE-COMMIT.txt': source_commit + '\n', 'BUILD-COMMIT.txt': manifest['build_commit'] + '\n'})
paths = sorted(output.glob('Stromvoice-v1.2-*.zip'))
(output / 'SHA256SUMS.txt').write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest() + '  ' + p.name + '\n' for p in paths), encoding='ascii')
for p in paths:
    print(p.name, p.stat().st_size, hashlib.sha256(p.read_bytes()).hexdigest())
