"""Summarize independent 300-sample mobile windows without pooling percentiles."""
import argparse,json,statistics
from collections import defaultdict
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('files',type=Path,nargs='+');a=p.parse_args()
groups=defaultdict(list)
for path in a.files:
    for run in json.loads(path.read_text()):
        key=tuple(run[k] for k in ('scene','lighting','shadow','atmosphere','art'))
        group={s['kind']:s for s in run['summaries'] if s['n']==300}
        if set(group)!={'wall','gpu'}:raise ValueError('missing complete 300-sample windows')
        groups[key].append((group,run))
out=[]
for key,runs in sorted(groups.items()):
    row=dict(zip(('scene','lighting','shadow','atmosphere','art'),key));row['runs']=len(runs)
    for kind in ('wall','gpu'):
        values=[r[0][kind] for r in runs]
        row[kind]={'median_of_medians_ms':statistics.median(x['median'] for x in values),
                   'p95_window_range_ms':[min(x['p95'] for x in values),max(x['p95'] for x in values)],
                   'miss_fraction_range':[min(x['miss'] for x in values),max(x['miss'] for x in values)]}
    mem=[r[1]['pss_kib'] for r in runs if r[1]['pss_kib'] is not None]
    row['pss_kib_range']=[min(mem),max(mem)] if mem else None
    out.append(row)
print(json.dumps(out,indent=2))
