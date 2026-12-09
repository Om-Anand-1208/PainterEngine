#!/usr/bin/env python3
"""Exercise transactional quality switching and five Home/return cycles with a synthetic pinch."""
import argparse,io,json,re,subprocess,time
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);p.add_argument('--final-tier',choices=('low','medium'),default='low');a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
APP='org.painterengine.mobile'
def adb(*args):return subprocess.run([a.adb,*args],capture_output=True,check=True,timeout=30).stdout.decode(errors='replace')
def logs(mark):return [x for x in adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines() if re.match(r'^\s*\d+\.\d+',x) and float(x.split()[0])>=mark]
def foreground():return any(APP+'/' in x and ('mResumedActivity' in x or 'topResumedActivity' in x or 'ResumedActivity' in x) for x in adb('shell','dumpsys','activity','activities').splitlines())
def wait(predicate,timeout=30):
    end=time.monotonic()+timeout
    while time.monotonic()<end:
        value=predicate()
        if value:return value
        time.sleep(.3)
    raise RuntimeError('Timed out waiting for lifecycle event')
def payload(line,marker):return line.split(marker,1)[1]
def screenshot(name):
    if not foreground():raise RuntimeError('PainterEngine lost foreground')
    data=subprocess.run([a.adb,'exec-out','screencap','-p'],capture_output=True,check=True,timeout=30).stdout
    image=Image.open(io.BytesIO(data)).convert('RGB')
    if image.size!=(1600,720):raise RuntimeError('Unexpected display size')
    image.crop((0,75,1600,675)).save(a.output/name)
def thermal():
    status=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice'))
    battery=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M)
    if not status or not battery:raise RuntimeError('Missing thermal readings')
    value={'thermal_status':int(status[1]),'battery_c':int(battery[1])/10}
    if value['thermal_status']>=3 or value['battery_c']>=40:raise RuntimeError('Thermal safety stop')
    return value
result={'cycles':[]}
try:
    result['initial_thermal']=thermal()
    adb('shell','am','force-stop',APP);mark=time.time()
    adb('shell','am','start','-n',APP+'/.PainterActivity','--es','painter_scene','m8cr3-corner','--es','painter_run','interactive','--es','painter_explore','on','--es','painter_quality','medium','--es','painter_sky','painted','--es','painter_probe','spread')
    wait(lambda:foreground() and any('PAINTER_ZOOM factor=' in x for x in logs(mark)),45)
    ls=logs(mark);before=[payload(x,'PAINTER_POSE event=zoom ') for x in ls if 'PAINTER_POSE event=zoom ' in x][-1]
    result['synthetic_zoom']=[payload(x,'PAINTER_ZOOM ') for x in ls if 'PAINTER_ZOOM ' in x][-1]
    zoom=dict(x.split('=',1) for x in result['synthetic_zoom'].split())
    if abs(float(zoom['factor'])-2)>0.05:raise RuntimeError('Synthetic pinch did not reach 2x')
    before+=' zoom='+zoom['factor']+' fov='+zoom['fov']
    initial=[payload(x,'PAINTER_WSI ') for x in ls if 'PAINTER_WSI ' in x]
    if not initial:raise RuntimeError('No initial WSI generation')
    initial_wsi=initial[-1].split('generation=',1)[1]
    time.sleep(1)
    adb('shell','input','tap','1032','144');time.sleep(.7);screenshot('menu.png')
    adb('shell','input','tap','1168','277');time.sleep(2)
    adb('shell','input','tap','400','277');time.sleep(2)
    if a.final_tier=='medium':adb('shell','input','tap','656','277');time.sleep(2)
    adb('shell','input','tap','1288','130');time.sleep(.5)
    changes=[payload(x,'PAINTER_QUALITY_COMMIT ') for x in logs(mark) if 'PAINTER_QUALITY_COMMIT ' in x]
    result['quality_commits']=changes
    if len(changes)<2 or any(x.split()[0]!='wsi='+initial_wsi for x in changes):raise RuntimeError('Quality change replaced WSI or did not commit')
    result['wsi_before']=initial_wsi;result['quality_commits']=changes
    saved=adb('shell','run-as',APP,'cat','files/painter-assets/quality.cfg').strip()
    result['saved_quality']=saved
    if not saved.startswith('m8q1 '+a.final_tier+' '):raise RuntimeError('Selected quality not saved')
    ls=logs(mark);scales=[payload(x,'PAINTER_SCALE ') for x in ls if 'PAINTER_SCALE requested=' in x]
    expected_scale='65' if a.final_tier=='low' else '80'
    if not scales or 'effective='+expected_scale not in scales[-1]:raise RuntimeError('Selected scale did not apply')
    result['selected_scale']=scales[-1]
    pid=adb('shell','pidof',APP).strip()
    for i in range(5):
        thermal()
        cycle_mark=time.time();adb('shell','input','keyevent','KEYCODE_HOME');time.sleep(2)
        if i==0:
            before_count=sum('PAINTER_SUMMARY kind=wall' in x for x in logs(cycle_mark));time.sleep(28)
            after_count=sum('PAINTER_SUMMARY kind=wall' in x for x in logs(cycle_mark))
            result['no_render_summaries_during_background']=before_count==after_count
            if before_count!=after_count:raise RuntimeError('Wall summaries appeared while backgrounded')
        adb('shell','am','start','-n',APP+'/.PainterActivity')
        def resumed():
            lines=logs(cycle_mark);poses=[x for x in lines if 'PAINTER_POSE event=first_frame ' in x]
            return (lines,poses[-1]) if foreground() and poses else None
        lines,pose=wait(resumed,45);pose=payload(pose,'PAINTER_POSE event=first_frame ')
        lost=[payload(x,'PAINTER_PHASE event=surface_loss ') for x in lines if 'PAINTER_PHASE event=surface_loss ' in x]
        restored=[payload(x,'PAINTER_PHASE event=first_frame ') for x in lines if 'PAINTER_PHASE event=first_frame ' in x]
        if not lost or not restored:raise RuntimeError('Missing phase telemetry on recovery')
        phase_before=float(lost[-1].split('value=',1)[1]);phase_after=float(restored[-1].split('value=',1)[1])
        phase_delta=(phase_after-phase_before)%(2*3.141592653589793)
        scale=[payload(x,'PAINTER_SCALE ') for x in lines if 'PAINTER_SCALE requested=' in x]
        ok=pose==before and scale and 'effective='+expected_scale in scale[-1] and adb('shell','pidof',APP).strip()==pid and phase_delta<.5
        result['cycles'].append({'cycle':i+1,'pose_unchanged':pose==before,'scale':scale[-1] if scale else None,'same_process':adb('shell','pidof',APP).strip()==pid,'phase_before':phase_before,'phase_after':phase_after,'phase_delta':phase_delta})
        if not ok:raise RuntimeError('Pose, scale or process changed on resume')
    result['final_thermal']=thermal();result['passed']=True
except Exception as error:
    result['failure']=str(error);print('FAILED',error,flush=True)
finally:
    (a.output/'result.json').write_text(json.dumps(result,indent=2)+'\n')
    try:adb('shell','input','keyevent','KEYCODE_HOME')
    except Exception:pass
if not result.get('passed'):raise SystemExit(1)
print('PASS synthetic pinch, changed scale, 30-second background and five recovery cycles')
