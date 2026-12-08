from benchmark_plan import plan
from analyze_runs import analyze
assert len(plan())==42 and plan()==plan()
assert len(plan(1))==14
r=dict(scene='pool',quality='medium',cap=30,scale=80,shadow=512,effects='all',scene_extent=[1280,576],windows=[dict(kind='wall',n=300,median=33.3,p95=35,mean=33.4),dict(kind='gpu',n=300,median=12,p95=14,mean=12)])
v=analyze([r,r]);assert len(v)==2 and v[0]['median_of_medians_ms']==12 and 'interval_rate_hz' not in v[0]
assert not v[1]['all_window_p95_within_budget'] and 29<v[1]['interval_rate_hz']<30
print('interleaved benchmark plan and analysis: PASS (synthetic inputs)')
