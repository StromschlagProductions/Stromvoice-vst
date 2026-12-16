"""Fetch eight real room recordings from a bounded prefix of BUT ReverbDB. Usage: python fetch_room.py OUTPUT_DIR"""
import urllib.request,tarfile,pathlib,json,hashlib,sys
out=pathlib.Path(sys.argv[1]).resolve();out.mkdir(parents=True,exist_ok=True)
u='https://merlin.fit.vutbr.cz/ReverbDB/BUT_ReverbDB_rel_19_06_LibriSpeech-Only.tgz'
meta=[];counts={}
with urllib.request.urlopen(u,timeout=45) as f,tarfile.open(fileobj=f,mode='r|gz') as t:
 for i,m in enumerate(t):
  if m.isfile() and m.size<5000000 and m.name.endswith('.wav') and 'test-clean/' in m.name:
   sp=m.name.split('test-clean/')[1].split('/')[0]
   if counts.get(sp,0)<2:
    data=t.extractfile(m).read();name=pathlib.PurePosixPath(m.name).name
    (out/name).write_bytes(data);counts[sp]=counts.get(sp,0)+1
    meta.append({'path':m.name,'local':name,'sha256':hashlib.sha256(data).hexdigest(),'bytes':len(data),'source':u});print('Saved',sp,name,flush=True)
   if len(counts)>=4 and all(v>=2 for v in counts.values()):break
  if i>1500:raise RuntimeError('Bounded archive scan ended')
(out/'sources.json').write_text(json.dumps(meta,indent=2)+'\n');print('DONE',counts)
