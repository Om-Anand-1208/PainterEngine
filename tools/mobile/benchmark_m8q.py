#!/usr/bin/env python3
"""Run the supplied interleaved M8Q plan; retain only allowlisted device evidence."""
import argparse, hashlib, importlib.util, json, math, random, re, subprocess, time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('m8q_plan', ROOT/'tasks/m8q_code/benchmark_plan.py')
plan = importlib.util.module_from_spec(spec); spec.loader.exec_module(plan)
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',type=Path,required=True);p.add_argument('--repeats',type=int,choices=(1,2,3),default=1);p.add_argument('--recovery',action='store_true');p.add_argument('--m8c-study',action='store_true');p.add_argument('--m8cr2-materials',action='store_true');p.add_argument('--m8cr3-sky',action='store_true');p.add_argument('--m8cr4-lake',action='store_true');p.add_argument('--apk',type=Path,default=Path.home()/'Downloads/PainterEngine-Mobile-Explore-debug.apk');a=p.parse_args()
if sum((a.recovery,a.m8c_study,a.m8cr2_materials,a.m8cr3_sky,a.m8cr4_lake))>1:p.error('choose one benchmark plan')
a.output.mkdir(parents=True,exist_ok=False)
APP='org.painterengine.mobile'
def adb(*args):return subprocess.run([a.adb,*args],capture_output=True,check=True,timeout=30).stdout.decode(errors='replace')
def thermal():
    s=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice')); t=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M)
    if not s or not t:raise RuntimeError('Missing thermal readings')
    result={'status':int(s[1]),'battery_c':int(t[1])/10}
    if result['status']>=3 or result['battery_c']>=40:raise RuntimeError('Thermal stop')
    return result
def fields(line, marker):return dict(x.split('=',1) for x in line.split(marker,1)[1].split() if '=' in x)
runs=[]
try:
    local_hash=hashlib.sha256(a.apk.read_bytes()).hexdigest()
    paths=[x[8:] for x in adb('shell','pm','path',APP).splitlines() if x.startswith('package:') and x.endswith('/base.apk')]
    if len(paths)!=1 or adb('shell','sha256sum',paths[0]).split()[0]!=local_hash:raise RuntimeError('Installed APK does not match local APK')
    (a.output/'manifest.json').write_text(json.dumps({'apk_sha256':local_hash,'plan_repeats':a.repeats},indent=2)+'\n')
    cases=[]
    if a.m8cr4_lake:
        for rep in range(1,a.repeats+1):
            cases.extend(dict(scene='jungle-r4',quality=name,scale=scale,shadow=512,effects=effects,cap=30,repeat=rep,kind='preset',sky='painted') for name,scale,effects in (('low',65,'off'),('medium',80,'all')))
    elif a.m8cr3_sky:
        for rep in range(1,a.repeats+1):
            block=[dict(scene='m8cr3-corner',quality=name,scale=scale,shadow=512,effects=effects,cap=30,repeat=rep,kind='preset',sky=sky) for name,scale,effects,sky in (('low',65,'off','painted'),('medium',80,'all','painted'),('medium',80,'all','analytic'))]
            random.Random(8301+rep).shuffle(block);cases.extend(block)
    elif a.m8cr2_materials:
        for rep in range(1,a.repeats+1):
            block=[dict(scene='m8cr2-'+name,quality='medium',scale=80,shadow=512,effects='clouds',cap=30,repeat=rep,kind='preset',art='standard',filter='hard') for name in ('rock-raw','rock-current','rock-anime','wood-raw','wood-current','wood-anime')]
            block += [dict(scene='m8cr2-rock-raw',quality='medium',scale=80,shadow=512,effects='clouds',cap=30,repeat=rep,kind='preset',art='standard',filter='pcf4'),dict(scene='m8cr2-rock-raw',quality='medium',scale=80,shadow=512,effects='clouds',cap=30,repeat=rep,kind='preset',art='anime',filter='hard'),dict(scene='m8cr2-rock-raw',quality='low',scale=65,shadow=512,effects='off',cap=30,repeat=rep,kind='preset',art='standard',filter='hard')]
            random.Random(8921+rep).shuffle(block);cases.extend(block)
    elif a.m8c_study:
        for rep in range(1,a.repeats+1):
            block=[dict(scene='m8c-hero-study',quality=name,scale=scale,shadow=512,effects=effects,cap=30,repeat=rep,kind='preset') for name,scale,effects in (('low',65,'off'),('medium',80,'clouds'))]
            random.Random(4821+rep).shuffle(block);cases.extend(block)
    elif a.recovery:
        for rep in range(1,a.repeats+1):
            block=[]
            for scene in ('pool','valley'):
                effects='all' if scene=='pool' else 'clouds'
                for scale in (65,100):block.append(dict(scene=scene,quality='custom',scale=scale,shadow=512,effects=effects,cap=60,repeat=rep,kind='scale-only'))
                for name,scale,shadow in (('medium',80,512),('high',100,1024)):block.append(dict(scene=scene,quality=name,scale=scale,shadow=shadow,effects=effects,cap=30,repeat=rep,kind='preset'))
            random.Random(4821+rep).shuffle(block);cases.extend(block)
    else:cases=plan.plan(a.repeats)
    for case in cases:
        row={'case':case,'start_thermal':thermal()}; runs.append(row)
        try:
            adb('shell','am','force-stop',APP);mark=time.time()
            cfg=dict(scene=case['scene'],lighting='shadow',atmosphere='daylight',art='standard',run='short',explore='off',daylight_style='anime',effects=case['effects'],phase='0',fps_cap=str(case['cap']))
            if 'art' in case:cfg['art']=case['art']
            if 'filter' in case:cfg['shadow_filter']=case['filter']
            if 'sky' in case:cfg['sky']=case['sky']
            if case['kind']=='preset':cfg['quality']=case['quality']
            else:cfg.update(render_scale=str(case['scale']),shadow_size=str(case['shadow']))
            cmd=['shell','am','start','-n',APP+'/.PainterActivity']
            for k,v in cfg.items():cmd+=['--es','painter_'+k,v]
            adb(*cmd);deadline=time.monotonic()+100;next_check=0;pss=None;was_foreground=False
            while time.monotonic()<deadline:
                lines=[]
                for line in adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines():
                    m=re.match(r'^\s*(\d+\.\d+)\s',line)
                    if m and float(m[1])>=mark:lines.append(line)
                qualities=[fields(x,'PAINTER_QUALITY ') for x in lines if 'PAINTER_QUALITY ' in x]
                scales=[fields(x,'PAINTER_SCALE ') for x in lines if 'PAINTER_SCALE requested=' in x]
                windows=[]
                for x in lines:
                    if 'PAINTER_SUMMARY ' not in x:continue
                    f=fields(x,'PAINTER_SUMMARY ')
                    if f.get('kind') not in ('gpu','gpu_shadow','gpu_scene','gpu_composite','wall','display','cpu_update','cpu_fence','cpu_acquire','cpu_record','cpu_submit','cpu_present') or f.get('n')!='300':continue
                    item={'kind':f['kind'],'n':300,**{k:float(f[k]) for k in ('median','p95','p99','max','miss','mean')}}
                    if not all(math.isfinite(item[k]) and item[k]>=0 for k in ('median','p95','p99','max','miss','mean')):raise RuntimeError('Invalid summary')
                    windows.append(item)
                if qualities and scales and pss is None:
                    m=re.search(r'TOTAL PSS:\s*([\d,]+)',adb('shell','dumpsys','meminfo',APP))
                    if m:pss=int(m[1].replace(',',''))
                kinds={v['kind'] for v in windows}
                if qualities and scales and {'gpu','gpu_shadow','gpu_scene','gpu_composite','wall'}<=kinds:break
                if time.monotonic()>=next_check:
                    thermal();next_check=time.monotonic()+5
                    foreground=any(APP+'/' in x and ('mResumedActivity' in x or 'topResumedActivity' in x or 'ResumedActivity' in x) for x in adb('shell','dumpsys','activity','activities').splitlines())
                    if was_foreground and not foreground:raise RuntimeError('PainterEngine lost foreground before complete measurement')
                    was_foreground |= foreground
                time.sleep(.5)
            else:raise RuntimeError('Required timing window or configuration missing')
            q=qualities[-1];s=scales[-1]
            if int(q['requested_scale'])!=case['scale'] or int(q['shadow'])!=case['shadow'] or int(q['fps_cap'])!=case['cap'] or int(s['effective'])!=case['scale']:raise RuntimeError('Applied configuration mismatch')
            if int(q['clouds'])!=int(case['effects'] in ('clouds','all')) or int(q['water'])!=int(case['effects'] in ('water','all')):raise RuntimeError('Applied effects mismatch')
            row.update(quality=q,scale=s,windows=windows,sampled_pss_kib=pss,end_thermal=thermal(),passed=True)
            print(case['scene'],case['kind'],case['quality'],case['scale'],'passed',flush=True)
        except BaseException as error:
            row['failure']=str(error) or type(error).__name__;raise
        finally:(a.output/'runs.json').write_text(json.dumps(runs,indent=2)+'\n')
finally:
    try:adb('shell','am','force-stop',APP)
    except Exception:pass
