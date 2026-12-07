#!/usr/bin/env python3
"""Analyze sanitized M8 mobile soak JSON; do not use a partial run as acceptance."""
import argparse,json,math,statistics
from pathlib import Path

def evaluate(data):
    samples=data['samples'];windows=data['windows'];duration=float(data['requested_seconds']);
    if not samples or not math.isfinite(duration) or duration<=0:raise ValueError('invalid run')
    elapsed=[float(s['elapsed_s']) for s in samples]
    if any(not math.isfinite(x) or x<0 for x in elapsed) or any(b<a for a,b in zip(elapsed,elapsed[1:])):raise ValueError('invalid sample times')
    out={'seconds':elapsed[-1],'requested_seconds':duration,'completed':data.get('completed') is True and elapsed[-1]>=duration,'max_battery_c':max(s['battery_c'] for s in samples),'max_thermal_status':max(s['thermal_status'] for s in samples),'max_sampled_pss_kib':max(s['pss_kib'] for s in samples)}
    for k in ('gpu','wall'):
        a=[w for w in windows if w['kind']==k and w['n']==300]
        if not a:continue
        for w in a:
            if any(not math.isfinite(float(w[x])) or w[x]<0 for x in ('median','p95','miss')) or w['miss']>1:raise ValueError('invalid window')
        n=min(12,len(a));out[k]={'windows':len(a),'first_window_medians_median_ms':statistics.median(w['median'] for w in a[:n]),'last_window_medians_median_ms':statistics.median(w['median'] for w in a[-n:]),'max_window_p95_ms':max(w['p95'] for w in a),'windows_with_any_miss':sum(w['miss']>0 for w in a)}
    return out
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('json',type=Path);a=p.parse_args();print(json.dumps(evaluate(json.loads(a.json.read_text())),indent=2))
