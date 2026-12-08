#!/usr/bin/env python3
"""Capture matched, cropped PainterEngine-only frames; no device identifiers."""
import argparse, io, json, subprocess, time
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);p.add_argument('--historical-only',action='store_true');a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
APP='org.painterengine.mobile'
def adb(*args,binary=False):
    out=subprocess.run([a.adb,*args],capture_output=True,check=True,timeout=30).stdout
    return out if binary else out.decode(errors='replace')
def logs():return adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def foreground():return any(APP+'/' in x and ('mResumedActivity' in x or 'topResumedActivity' in x or 'ResumedActivity' in x) for x in adb('shell','dumpsys','activity','activities').splitlines())
result=[]
try:
    for scene in (('pool',) if a.historical_only else ('pool','valley')):
        for quality in (('historical',) if a.historical_only else ('low','medium','high','ultra')):
            adb('shell','am','force-stop',APP);before=set(x for x in logs() if 'PAINTER_BOOT ' in x)
            cmd=['shell','am','start','-n',APP+'/.PainterActivity','--es','painter_scene',scene,'--es','painter_run','interactive','--es','painter_explore','off','--es','painter_daylight_style','anime','--es','painter_phase','0']
            if quality!='historical':cmd+=['--es','painter_quality',quality]
            adb(*cmd)
            until=time.monotonic()+45
            while time.monotonic()<until:
                lines=logs();boots=[i for i,x in enumerate(lines) if 'PAINTER_BOOT ' in x and x not in before]
                if boots and foreground() and any('PAINTER_SCALE requested=' in x for x in lines[boots[-1]:]) and any('first_frame' in x for x in lines[boots[-1]:]):break
                time.sleep(.25)
            else:raise RuntimeError('No foreground frame for '+scene+' '+quality)
            time.sleep(.5)
            if not foreground():raise RuntimeError('Foreground lost')
            im=Image.open(io.BytesIO(adb('exec-out','screencap','-p',binary=True))).convert('RGB')
            if im.size!=(1600,720):raise RuntimeError('Unexpected screen size')
            name=scene+'-'+quality+'.png';im.crop((0,75,1600,675)).save(a.output/name)
            result.append({'scene':scene,'quality':quality,'image':name,'scale':[x.split('PAINTER_SCALE ',1)[1] for x in lines[boots[-1]:] if 'PAINTER_SCALE requested=' in x][-1]});print('captured',name,flush=True)
finally:
    (a.output/'captures.json').write_text(json.dumps(result,indent=2)+'\n')
    try:adb('shell','input','keyevent','KEYCODE_HOME')
    except Exception:pass
