from soak_eval import evaluate
s={'requested_seconds':900,'completed':False,'samples':[{'elapsed_s':375.74,'battery_c':32,'thermal_status':0,'pss_kib':123404}],'windows':[{'kind':'wall','n':300,'median':16.7,'p95':18.0,'miss':0}]}
assert not evaluate(s)['completed'];s['completed']=True;assert not evaluate(s)['completed'];s['samples'][0]['elapsed_s']=900;assert evaluate(s)['completed'];print('PASS soak completion gate and partial-run rejection')
