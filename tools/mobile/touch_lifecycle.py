"""Exercise app-only injected touch and Home/resume; save redacted evidence."""
import argparse, io, json, re, subprocess, time
from pathlib import Path
from PIL import Image,ImageChops

p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',type=Path,required=True);a=p.parse_args()
a.output.mkdir(parents=True,exist_ok=True)
def adb(*c,binary=False):
    x=subprocess.run([a.adb,*c],capture_output=True,timeout=30,check=True).stdout
    return x if binary else x.decode(errors='replace')
def logs():return adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def foreground():return any('org.painterengine.mobile/' in x and ('mResumedActivity' in x or 'topResumedActivity' in x or 'ResumedActivity' in x) for x in adb('shell','dumpsys','activity','activities').splitlines())
def shot(name):
    if not foreground():raise RuntimeError('PainterEngine is not foreground')
    im=Image.open(io.BytesIO(adb('exec-out','screencap','-p',binary=True))).convert('RGB')
    if im.size!=(1600,720):raise RuntimeError('Unexpected screenshot size')
    im=im.crop((0,75,1600,675));im.save(a.output/name);return im
def last_boot():
    b=[x for x in logs() if 'PAINTER_BOOT ' in x];return b[-1] if b else None
result={}
try:
    before=last_boot()
    adb('shell','am','start','-n','org.painterengine.mobile/.PainterActivity','--es','painter_scene','valley','--es','painter_lighting','shadow','--es','painter_shadow_size','512','--es','painter_atmosphere','daylight','--es','painter_art','standard','--es','painter_run','interactive','--es','painter_explore','off')
    deadline=time.monotonic()+45
    while time.monotonic()<deadline:
        boot=last_boot()
        if boot and boot!=before and foreground():break
        time.sleep(.5)
    else:raise RuntimeError('interactive valley failed to start')
    time.sleep(1);initial=shot('touch-before.png')
    time.sleep(.5);still=shot('touch-still.png')
    adb('shell','input','swipe','350','400','350','300','900')
    adb('shell','input','swipe','1200','350','1320','350','500')
    time.sleep(.5);moved=shot('touch-after.png')
    def changed(a,b):return sum(x!=(0,0,0) for x in ImageChops.difference(a,b).getdata())
    still_count=changed(initial,still); moved_count=changed(still,moved)
    if moved_count<=max(1000,still_count*2):raise RuntimeError('Injected touches did not produce a distinguishable view change')
    result.update(still_changed_pixels=still_count,moved_changed_pixels=moved_count,touch_injection_pass=True)
    pid=adb('shell','pidof','org.painterengine.mobile').strip()
    adb('shell','input','keyevent','KEYCODE_HOME');time.sleep(2)
    count1=sum('PAINTER_SUMMARY kind=wall' in x for x in logs());time.sleep(7)
    count2=sum('PAINTER_SUMMARY kind=wall' in x for x in logs())
    result['no_new_wall_summaries_while_home']=count1==count2
    adb('shell','am','start','-n','org.painterengine.mobile/.PainterActivity');time.sleep(8)
    newpid=adb('shell','pidof','org.painterengine.mobile').strip()
    result['same_process_after_home']=bool(pid and pid==newpid)
    result['same_native_boot_after_home']=last_boot()==boot
    result['foreground_after_resume']=foreground()
    result['new_wall_summary_after_resume']=sum('PAINTER_SUMMARY kind=wall' in x for x in logs())>count2
    if not all(result[k] for k in ('no_new_wall_summaries_while_home','foreground_after_resume','new_wall_summary_after_resume')):raise RuntimeError('Home/resume checks incomplete')
    shot('resume.png');print('PASS: injected movement/look changed view; Home paused summaries and resume restarted them')
except Exception as e:
    result['failure']=str(e);print('FAILED:',e,flush=True)
finally:
    (a.output/'touch-lifecycle.json').write_text(json.dumps(result,indent=2)+'\n')
if 'failure' in result:raise SystemExit(1)
