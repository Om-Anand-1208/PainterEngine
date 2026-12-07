"""Run a short, app-only injected jump test; save cropped and sanitized evidence."""
import argparse, io, json, re, subprocess, time
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
def adb(*args,binary=False):
 out=subprocess.run([a.adb,*args],capture_output=True,check=True,timeout=30).stdout
 return out if binary else out.decode(errors='replace')
def lines():return [x for x in adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines() if re.match(r'^\s*\d+\.\d+',x)]
def foreground():return any('org.painterengine.mobile/' in s and ('mResumedActivity' in s or 'topResumedActivity' in s or 'ResumedActivity' in s) for s in adb('shell','dumpsys','activity','activities').splitlines())
def shot(name):
 if not foreground():raise RuntimeError('PainterEngine not foreground')
 image=Image.open(io.BytesIO(adb('exec-out','screencap','-p',binary=True))).convert('RGB')
 if image.size!=(1600,720):raise RuntimeError('unexpected screenshot size')
 image.crop((0,75,1600,675)).save(a.output/name)
def after(start):return [x for x in lines() if float(x.split()[0])>=start]
def wait(condition,seconds=20):
 end=time.monotonic()+seconds
 while time.monotonic()<end:
  if condition():return
  time.sleep(.1)
 raise RuntimeError('timed out waiting for engine event')
result={}
try:
 adb('shell','am','force-stop','org.painterengine.mobile');started=time.time()
 adb('shell','am','start','-n','org.painterengine.mobile/.PainterActivity','--es','painter_scene','valley','--es','painter_run','interactive','--es','painter_explore','on')
 wait(lambda:foreground() and any('PAINTER_POSE event=first_frame' in x for x in after(started)))
 shot('jump-button.png')
 for view in ('third','first'):
  if view=='first':
   adb('shell','input','tap','1424','166')
   wait(lambda:any('PAINTER_POSE event=toggle view=first' in x for x in after(started)))
  prior=set(x for x in lines() if 'PAINTER_JUMP ' in x)
  adb('shell','input','tap','1200','547')
  wait(lambda:any('PAINTER_JUMP event=land' in x and x not in prior for x in lines()))
  events=[x.split('PAINTER_JUMP ',1)[1] for x in lines() if 'PAINTER_JUMP ' in x and x not in prior]
  result[view+'_observed']=events
  if not all(any('event='+k in x for x in events) for k in ('takeoff','apex','land')):raise RuntimeError('incomplete jump events: '+view)
  apex=float(re.search(r'height=([\d.]+)',next(x for x in events if 'event=apex' in x))[1]);
  if not .8<apex<1.1:raise RuntimeError('unexpected apex: '+str(apex))
  result[view]={'events':events,'apex_height_m':apex}
 result['passed']=True
except Exception as error:
 result['failure']=str(error); print('FAILED:',error,flush=True)
finally:
 try:adb('shell','input','keyevent','KEYCODE_HOME')
 except Exception:pass
 (a.output/'jump.json').write_text(json.dumps(result,indent=2)+'\n')
if not result.get('passed'):raise SystemExit(1)
print('PASS: actual TPS and FPS jump takeoff, apex and landing')
