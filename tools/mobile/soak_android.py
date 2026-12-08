"""Bounded active exploration; records allowlisted summaries and thermal samples.

Stops on severe Android thermal status, battery >=40 C, loss of foreground,
or device errors. It restarts only PainterEngine at the beginning and backgrounds it at the end.
"""
import argparse, hashlib, io, json, re, subprocess, time
from pathlib import Path
from PIL import Image

p=argparse.ArgumentParser()
p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path)
p.add_argument('--seconds',type=int,default=900)
p.add_argument('--explore',choices=('on','off'),default='on')
p.add_argument('--scene',choices=('valley','pool'),default='valley')
p.add_argument('--style',choices=('classic','anime'),default='classic')
p.add_argument('--effects',choices=('off','clouds','water','all'),default='off')
p.add_argument('--quality',choices=('low','medium','high','ultra'))
p.add_argument('--render-scale',type=int,choices=range(50,101))
p.add_argument('--fps-cap',type=int,choices=(30,60))
p.add_argument('--apk',type=Path,default=Path.home()/'Downloads/PainterEngine-Mobile-Explore-debug.apk')
a=p.parse_args()
if not 10<=a.seconds<=900:raise SystemExit('seconds must be in [10,900]')
if a.scene!='pool' and a.effects in ('water','all'):raise SystemExit('Water effects require the pool scene')
a.output.mkdir(parents=True,exist_ok=True)
def adb(*command,binary=False):
    p=subprocess.run([a.adb,*command],capture_output=True,timeout=30,check=True)
    return p.stdout if binary else p.stdout.decode(errors='replace')
def status():
    battery=adb('shell','dumpsys','battery'); thermal=adb('shell','dumpsys','thermalservice')
    temp=re.search(r'^\s*temperature:\s*(\d+)',battery,re.M); severity=re.search(r'Thermal Status:\s*(\d+)',thermal)
    if not temp or not severity:raise RuntimeError('Missing thermal readings')
    t=int(temp.group(1))/10; s=int(severity.group(1))
    if s>=3 or t>=40:raise RuntimeError(f'Thermal safety stop: status={s}, battery={t} C')
    return {'battery_c':t,'thermal_status':s}
def foreground():
    return any('org.painterengine.mobile/' in line and ('mResumedActivity' in line or 'topResumedActivity' in line or 'ResumedActivity' in line) for line in adb('shell','dumpsys','activity','activities').splitlines())
def screenshot(name):
    if not foreground():return False
    image=Image.open(io.BytesIO(adb('exec-out','screencap','-p',binary=True))).convert('RGB')
    if image.size!=(1600,720):return False
    image.crop((0,75,1600,675)).save(a.output/name)
    return True
def loglines():return adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
samples=[]; windows=[]; seen=set()
result={'requested_seconds':a.seconds,'samples':samples,'windows':windows,'completed':False,'requested_config':{'scene':a.scene,'style':a.style,'effects':a.effects,'explore':a.explore,'quality':a.quality,'render_scale':a.render_scale,'fps_cap':a.fps_cap}};start=None
def collect_windows(lines,elapsed):
    for line in lines:
        if 'PAINTER_SUMMARY ' not in line or line in seen:continue
        if float(line.split()[0])<boot_epoch:continue
        f=dict(x.split('=',1) for x in line.split('PAINTER_SUMMARY ',1)[1].split() if '=' in x)
        if f.get('kind') in ('wall','gpu','gpu_shadow','gpu_scene','gpu_composite','display','cpu_update','cpu_fence','cpu_acquire','cpu_record','cpu_submit','cpu_present'):
            windows.append({'elapsed_s':round(elapsed,2),'kind':f['kind'],'n':int(f['n']),**{k:float(f[k]) for k in ('median','p95','p99','max','miss','mean')}})
            seen.add(line)
try:
    if not a.apk.is_file():raise RuntimeError('Local APK not found')
    local_hash=hashlib.sha256(a.apk.read_bytes()).hexdigest()
    paths=[line[8:] for line in adb('shell','pm','path','org.painterengine.mobile').splitlines() if line.startswith('package:') and line.endswith('/base.apk')]
    if len(paths)!=1:raise RuntimeError('Could not identify installed base APK')
    installed_hash=adb('shell','sha256sum',paths[0]).split()[0]
    if not re.fullmatch(r'[a-f0-9]{64}',installed_hash) or local_hash!=installed_hash:raise RuntimeError('Installed APK does not match the selected local APK')
    version=re.search(r'versionName=([^\s]+)',adb('shell','dumpsys','package','org.painterengine.mobile'))
    if not version:raise RuntimeError('App version unavailable')
    result.update(apk_sha256=local_hash,installed_apk_sha256=installed_hash,version_name=version[1])
    status(); old=[line for line in loglines() if 'PAINTER_BOOT ' in line];before=old[-1] if old else None
    adb('shell','am','force-stop','org.painterengine.mobile')
    command=['shell','am','start','-n','org.painterengine.mobile/.PainterActivity','--es','painter_scene',a.scene,'--es','painter_lighting','shadow','--es','painter_atmosphere','daylight','--es','painter_art','standard','--es','painter_run','interactive','--es','painter_explore',a.explore,'--es','painter_daylight_style',a.style,'--es','painter_effects',a.effects]
    if not a.quality:command+=['--es','painter_shadow_size','512']
    if a.quality:command+=['--es','painter_quality',a.quality]
    if a.render_scale:command+=['--es','painter_render_scale',str(a.render_scale)]
    if a.fps_cap:command+=['--es','painter_fps_cap',str(a.fps_cap)]
    adb(*command)
    deadline=time.monotonic()+45
    while time.monotonic()<deadline:
        lines=loglines(); boots=[i for i,x in enumerate(lines) if 'PAINTER_BOOT ' in x]
        if boots and lines[boots[-1]]!=before and any('PAINTER_SURFACE ' in x for x in lines[boots[-1]:]) and foreground():
            required=(a.quality or a.render_scale or a.fps_cap)
            after=lines[boots[-1]:]
            if not required or (any('PAINTER_QUALITY ' in x for x in after) and any('PAINTER_SCALE requested=' in x for x in after)):break
        time.sleep(.5)
    else:raise RuntimeError('Selected scene did not start')
    if 'scene='+a.scene not in lines[boots[-1]] or 'explore='+a.explore not in lines[boots[-1]]:raise RuntimeError('Unexpected app preset')
    effectlines=[line for line in lines[:boots[-1]] if 'PAINTER_EFFECTS ' in line]
    if not effectlines or ('mode='+a.effects+' style='+a.style) not in effectlines[-1]:raise RuntimeError('Unexpected effects preset')
    result['boot_config']=lines[boots[-1]].split('PAINTER_BOOT ',1)[1]
    result['effect_config']=effectlines[-1].split('PAINTER_EFFECTS ',1)[1]
    qualities=[line.split('PAINTER_QUALITY ',1)[1] for line in lines[boots[-1]:] if 'PAINTER_QUALITY ' in line]
    scales=[line.split('PAINTER_SCALE ',1)[1] for line in lines[boots[-1]:] if 'PAINTER_SCALE requested=' in line]
    if a.quality or a.render_scale or a.fps_cap:
        if not qualities or not scales:raise RuntimeError('Missing applied quality/scale telemetry')
        quality=dict(x.split('=',1) for x in qualities[-1].split() if '=' in x)
        scale=dict(x.split('=',1) for x in scales[-1].split() if '=' in x)
        expected_scale=a.render_scale or {'low':65,'medium':80,'high':100,'ultra':100}.get(a.quality,100)
        expected_cap=a.fps_cap or (30 if a.quality else 0)
        if (a.quality and quality.get('tier')!=a.quality) or int(quality['fps_cap'])!=expected_cap or int(scale['effective'])!=expected_scale:raise RuntimeError('Applied quality settings mismatch')
        result.update(applied_quality=quality,applied_scale=scale)
    # Exclude any summaries accumulated before this soak when reusing an interactive app.
    existing=lines[boots[-1]:]
    seen.update(x for x in existing if 'PAINTER_SUMMARY ' in x)
    boot=lines[boots[-1]]; boot_epoch=float(boot.split()[0]); result['boot_epoch']=boot_epoch
    app_pid=adb('shell','pidof','org.painterengine.mobile').strip()
    if not app_pid:raise RuntimeError('Missing initial app process')
    start=time.monotonic(); next_sample=0; next_swipe=0; swipe_index=0; first=False
    while time.monotonic()-start<a.seconds:
        elapsed=time.monotonic()-start
        if not foreground():raise RuntimeError('PainterEngine lost foreground')
        if not first and elapsed>=2:first=screenshot('first.png')
        if elapsed>=next_sample:
            sample={'elapsed_s':round(elapsed,2),**status()}
            mem=adb('shell','dumpsys','meminfo','org.painterengine.mobile');m=re.search(r'TOTAL PSS:\s*([\d,]+)',mem)

            if not m:raise RuntimeError('Missing process memory telemetry')
            sample['pss_kib']=int(m.group(1).replace(',',''))
            latest=loglines()
            if any('PAINTER_BOOT ' in line and line!=boot and float(line.split()[0])>boot_epoch for line in latest):raise RuntimeError('App restarted during sustained test')
            if adb('shell','pidof','org.painterengine.mobile').strip()!=app_pid:raise RuntimeError('App process changed during sustained test')
            collect_windows(latest, elapsed)
            samples.append(sample)
            (a.output/'soak.json').write_text(json.dumps(result,indent=2)+'\n')
            print('soak',round(elapsed),'seconds; battery',sample['battery_c'],'C; thermal',sample['thermal_status'],flush=True)
            next_sample=elapsed+15
        if elapsed>=next_swipe:
            # Small alternating forward/backward walks keep this bounded near the arch.
            if a.explore=='on':
                y2='475' if swipe_index%2==0 else '615'
                adb('shell','input','swipe','208','547','208',y2,'700')
            else:
                y2='300' if swipe_index%2==0 else '500'
                adb('shell','input','swipe','350','400','350',y2,'700')
            swipe_index+=1;next_swipe=elapsed+5
        time.sleep(.4)
    if not foreground():raise RuntimeError('PainterEngine lost foreground at completion')
    elapsed=round(time.monotonic()-start,2); last={'elapsed_s':elapsed,**status()}
    mem=adb('shell','dumpsys','meminfo','org.painterengine.mobile'); m=re.search(r'TOTAL PSS:\s*([\d,]+)',mem)
    if not m:raise RuntimeError('Missing final process memory telemetry')
    last['pss_kib']=int(m.group(1).replace(',','')); samples.append(last)
    if adb('shell','pidof','org.painterengine.mobile').strip()!=app_pid:raise RuntimeError('App process changed before completion')
    collect_windows(loglines(),elapsed)
    screenshot('last.png'); result['completed']=True;result['elapsed_s']=elapsed
except Exception as error:
    result['failure']=str(error); print('SOAK STOPPED:',error,flush=True)
finally:
    try:adb('shell','input','keyevent','KEYCODE_HOME')
    except Exception:pass
    (a.output/'soak.json').write_text(json.dumps(result,indent=2)+'\n')
if not result['completed']:raise SystemExit(1)
