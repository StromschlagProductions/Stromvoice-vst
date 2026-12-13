import pathlib, re, sys
logs = '\n'.join(p.read_text(errors='replace') for p in pathlib.Path(sys.argv[1]).glob('*.txt'))
if re.search(r'(?m)(FAILED!!|^\s*\*{3} FAILED|^\s*FAILURE\s*$|!!! Test \d+ failed)', logs):
    raise SystemExit('pluginval reported failure')
if not re.search(r'(?m)^SUCCESS\s*$', logs):
    raise SystemExit('pluginval did not confirm SUCCESS')
print('pluginval completed successfully')
