#!/usr/bin/env python3
"""Exercise quality switching and five Home/return cycles with a synthetic pinch."""
import argparse,json,re,subprocess,time
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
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
result={'cycles':[]}
try:
    adb('shell','am','force-stop',APP);mark=time.time()
    adb('shell','am','start','-n',APP+'/.PainterActivity','--es','painter_scene','pool','--es','painter_run','interactive','--es','painter_explore','on','--es','painter_quality','medium','--es','painter_probe','spread')
    wait(lambda:foreground() and any('PAINTER_ZOOM factor=' in x for x in logs(mark)),45)
    ls=logs(mark);before=[payload(x,'PAINTER_POSE event=zoom ') for x in ls if 'PAINTER_POSE event=zoom ' in x][-1]
    result['synthetic_zoom']=[payload(x,'PAINTER_ZOOM ') for x in ls if 'PAINTER_ZOOM ' in x][-1]
    zoom=dict(x.split('=',1) for x in result['synthetic_zoom'].split())
    if abs(float(zoom['factor'])-2)>0.05:raise RuntimeError('Synthetic pinch did not reach 2x')
    before+=' zoom='+zoom['factor']+' fov='+zoom['fov']
    adb('shell','input','tap','1032','144');time.sleep(.5);adb('shell','input','tap','400','277');time.sleep(2);adb('shell','input','tap','1288','130');time.sleep(.5)
    ls=logs(mark);scales=[payload(x,'PAINTER_SCALE ') for x in ls if 'PAINTER_SCALE requested=' in x]
    if not scales or 'effective=65' not in scales[-1]:raise RuntimeError('Low selection did not apply')
    result['selected_scale']=scales[-1]
    pid=adb('shell','pidof',APP).strip()
    for i in range(5):
        cycle_mark=time.time();adb('shell','input','keyevent','KEYCODE_HOME');time.sleep(30 if i==0 else 2)
        adb('shell','am','start','-n',APP+'/.PainterActivity')
        def resumed():
            lines=logs(cycle_mark);poses=[x for x in lines if 'PAINTER_POSE event=first_frame ' in x]
            return (lines,poses[-1]) if foreground() and poses else None
        lines,pose=wait(resumed,45);pose=payload(pose,'PAINTER_POSE event=first_frame ')
        scale=[payload(x,'PAINTER_SCALE ') for x in lines if 'PAINTER_SCALE requested=' in x]
        ok=pose==before and scale and 'effective=65' in scale[-1] and adb('shell','pidof',APP).strip()==pid
        result['cycles'].append({'cycle':i+1,'pose_unchanged':pose==before,'scale':scale[-1] if scale else None,'same_process':adb('shell','pidof',APP).strip()==pid})
        if not ok:raise RuntimeError('Pose, scale or process changed on resume')
    result['passed']=True
except Exception as error:
    result['failure']=str(error);print('FAILED',error,flush=True)
finally:
    (a.output/'result.json').write_text(json.dumps(result,indent=2)+'\n')
    try:adb('shell','input','keyevent','KEYCODE_HOME')
    except Exception:pass
if not result.get('passed'):raise SystemExit(1)
print('PASS synthetic pinch, changed scale, 30-second background and five recovery cycles')
