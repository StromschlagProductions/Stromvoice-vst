"""Usage: DOCS_VALIDATION_0.5_DIR OUTPUT_DIR. Standard, exportable report figures."""
import json,pathlib,sys
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
r,out=map(pathlib.Path,sys.argv[1:3]);out.mkdir(parents=True,exist_ok=True)
d=json.loads((r/'clean-output-timing.json').read_text());fig,ax=plt.subplots(figsize=(7,3.8))
for version,col in [('v04','#708090'),('v05','#c98e24')]:
 row=next(x for x in d['cases'] if x['version']==version and x['clean']==100 and x['enhance']==0);ax.plot(row['time_seconds_after_stop'],row['measured_curve_db'],label=version,color=col)
ax.set(xlim=(0,1.3),ylim=(-32,1),xlabel='Seconds after end of 1 kHz burst',ylabel='Measured output energy relative to CLEAN 0 (dB)',title='CLEAN 100: actual output, persistent -80 dBFS background');ax.grid(alpha=.25);ax.legend();fig.tight_layout();fig.savefig(out/'clean-output-timing.png',dpi=180);fig.savefig(out/'clean-output-timing.svg');plt.close(fig)
d=json.loads((r/'deess-24k.json').read_text());fig,ax=plt.subplots(figsize=(7,3.8))
for mode,col in [('eq','#708090'),('deess','#3a8576'),('both','#c98e24')]:
 for i,sp in enumerate(['6930','1320','260','5639']):
  g=[x for x in d['cases'] if x['speaker']==sp and x['mode']==mode];ax.plot([0]+[x['enhance'] for x in g],[0]+[x['sibilant_hf_vs_EN0_db'] for x in g],color=col,alpha=.8,label=mode if i==0 else None)
ax.set(xlabel='ENHANCE (%)',ylabel='Sibilant 4–11.5 kHz energy versus ENHANCE 0 (dB)',title='Four real voices: raw full-output measurements');ax.grid(alpha=.25);ax.legend();fig.tight_layout();fig.savefig(out/'deess-24k.png',dpi=180);fig.savefig(out/'deess-24k.svg');plt.close(fig)
d=json.loads((r/'rooms.json').read_text());fig,ax=plt.subplots(figsize=(7,3.8))
for kind,col in [('echo31','#c98e24'),('echo65','#3a8576')]:
 for i,sp in enumerate(['6930','1320','260','5639']):
  g=[x for x in d['cases'] if x['speaker']==sp and x['kind']==kind];ax.plot([x['amount'] for x in g],[x['before_error_db']-x['after_error_db'] for x in g],color=col,label=kind if i==0 else None)
ax.set(xlabel='DE-REVERB (%)',ylabel='Known-reference reconstruction-error improvement (dB)',title='Qualified fixed single reflections only; diffuse/early cases: 0 dB');ax.grid(alpha=.25);ax.legend();fig.tight_layout();fig.savefig(out/'echo-known-reference.png',dpi=180);fig.savefig(out/'echo-known-reference.svg');plt.close(fig)
