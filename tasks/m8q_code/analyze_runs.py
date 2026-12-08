"""Analyze M8Q raw windows without calling render-return intervals presentation FPS."""
import argparse, json, math, statistics as st
from pathlib import Path

def analyze(runs):
    groups={}
    for r in runs:
        key=tuple(r[k] for k in ('scene','quality','cap','scale','shadow','effects'))
        assert r['scene_extent'][0]*r['scene_extent'][1]>0
        for w in r['windows']:
            if w['kind'] not in ('wall','gpu','shadow','scene','composite','present'): continue
            if w['n']<120: raise ValueError('short timing window')
            if any(not math.isfinite(w[k]) or w[k]<=0 for k in ('median','p95','mean')):raise ValueError('invalid timing window')
            groups.setdefault((*key,w['kind']),[]).append(w)
    rows=[]
    for key,v in sorted(groups.items()):
        scene,quality,cap,scale,shadow,effects,kind=key
        row=dict(scene=scene,quality=quality,cap=cap,scale=scale,shadow=shadow,effects=effects,kind=kind,windows=len(v),median_of_medians_ms=st.median(w['median'] for w in v),p95_min_ms=min(w['p95'] for w in v),p95_max_ms=max(w['p95'] for w in v))
        if kind in ('wall','present'):
            row['interval_rate_hz']=1000*sum(w['n'] for w in v)/sum(w['n']*w['mean'] for w in v)
            row['all_window_p95_within_budget']=all(w['p95']<=1000/int(cap) for w in v)
        rows.append(row)
    return rows
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('input',type=Path);p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.write_text(json.dumps(analyze(json.loads(a.input.read_text())),indent=2)+'\n')
