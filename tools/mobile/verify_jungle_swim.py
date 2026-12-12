#!/usr/bin/env python3
"""Bounded Android smoke test: entry, dive, surface and sanitized app screenshots."""
import argparse,io,json,re,subprocess,time
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);p.add_argument('--scene',default='jungle-lake',choices=('jungle-lake','jungle-r4','jungle-r5','jungle-r5-art','jungle-r5-authored'));a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False);app='org.painterengine.mobile';result={}
def adb(*x,binary=False):
 r=subprocess.run([a.adb,*x],capture_output=True,check=True,timeout=30).stdout;return r if binary else r.decode(errors='replace')
def safe():
 t=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M);s=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice'))
 if not t or not s or int(t[1])>=400 or int(s[1])>=3:raise RuntimeError('Missing or unsafe thermal status')
 return {'battery_c':int(t[1])/10,'thermal_status':int(s[1])}
def logs(mark):return [x for x in adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines() if re.match(r'^\s*\d+\.\d+',x) and float(x.split()[0])>=mark]
def foreground():return any(app+'/' in x and ('topResumedActivity' in x or 'mResumedActivity' in x) for x in adb('shell','dumpsys','activity','activities').splitlines())
def wait(pred,seconds=40):
 end=time.monotonic()+seconds
 while time.monotonic()<end:
  v=pred()
  if v:return v
  time.sleep(.3)
 raise RuntimeError('Timed out waiting for requested event')
def shot(name):
 if not foreground():raise RuntimeError('App lost foreground')
 im=Image.open(io.BytesIO(adb('exec-out','screencap','-p',binary=True))).convert('RGB')
 if im.size!=(1600,720):raise RuntimeError('Unexpected capture size')
 im.crop((0,75,1600,675)).save(a.output/name)
try:
 result['start_thermal']=safe();adb('shell','am','force-stop',app);mark=time.time()
 adb('shell','am','start','-n',app+'/.PainterActivity','--es','painter_scene',a.scene,'--es','painter_run','interactive','--es','painter_explore','on','--es','painter_quality','medium','--es','painter_fps_cap','30')
 wait(lambda:foreground() and any('PAINTER_POSE event=first_frame' in x for x in logs(mark)),60);time.sleep(1);shot('shore.png')
 entered=False
 for _ in range(3):
  safe();adb('shell','input','swipe','208','547','208','425','5000');time.sleep(.5)
  if any('PAINTER_LAKE swimming=1' in x for x in logs(mark)):entered=True;break
 if not entered:raise RuntimeError('Did not reach water with synthetic joystick')
 result['entered_water']=True
 if a.scene in ('jungle-r4','jungle-r5','jungle-r5-art','jungle-r5-authored'):
  result['rejected_droplets_disabled']=not any('PAINTER_SPLASH event=entry' in x for x in logs(mark))
  result['ring_triggered']=any('PAINTER_RIPPLE kind=impact' in x for x in logs(mark))
  if not result['ring_triggered']:raise RuntimeError('No ring entry event observed')
  if not result['rejected_droplets_disabled']:raise RuntimeError('Rejected droplets were emitted')
 shot('surface.png')
 # Entry is shallow; move farther from the bank before requesting a dive.
 safe();adb('shell','input','swipe','208','547','208','425','4000');time.sleep(.5)
 diveMark=time.time();adb('shell','input','tap','1008','547')
 wait(lambda:any('PAINTER_LAKE swimming=1 underwater=1' in x for x in logs(diveMark)),15);result['underwater']=True;shot('underwater.png')
 surfaceMark=time.time();adb('shell','input','tap','1200','547')
 wait(lambda:any('PAINTER_LAKE swimming=1 underwater=0' in x for x in logs(surfaceMark)),15);result['resurfaced']=True
 result['end_thermal']=safe();result['passed']=True
except Exception as e:result['failure']=str(e);print('FAILED',e,flush=True)
finally:
 (a.output/'result.json').write_text(json.dumps(result,indent=2)+'\n')
 try:adb('shell','am','force-stop',app)
 except Exception:pass
if not result.get('passed'):raise SystemExit(1)
print('PASS synthetic lake entry, dive and resurfacing',flush=True)
