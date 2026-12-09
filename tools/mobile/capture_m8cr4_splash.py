#!/usr/bin/env python3
"""Capture a bounded R4 splash test on an unlocked Android device."""
import argparse,io,json,re,subprocess,time
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False);app='org.painterengine.mobile';result={}
def adb(*args,binary=False):
 out=subprocess.run([a.adb,*args],capture_output=True,check=True,timeout=30).stdout
 return out if binary else out.decode(errors='replace')
def thermal():
 b=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M);t=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice'))
 if not b or not t or int(b[1])>=400 or int(t[1])>=3:raise RuntimeError('Thermal status missing or unsafe')
 return {'battery_c':int(b[1])/10,'status':int(t[1])}
def logs(mark):
 return [x for x in adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines() if re.match(r'^\s*\d+\.\d+',x) and float(x.split()[0])>=mark]
try:
 result['start_thermal']=thermal();adb('shell','am','force-stop',app);mark=time.time()
 adb('shell','am','start','-n',app+'/.PainterActivity','--es','painter_scene','jungle-r4','--es','painter_run','interactive','--es','painter_explore','on','--es','painter_quality','medium')
 deadline=time.monotonic()+60
 while time.monotonic()<deadline and not any('PAINTER_POSE event=first_frame' in x for x in logs(mark)):time.sleep(.25)
 if time.monotonic()>=deadline:raise RuntimeError('First frame timed out')
 result['event']=False
 for i in range(80):
  if i%10==0:thermal()
  adb('shell','input','swipe','208','547','208','425','100')
  if any('PAINTER_SPLASH event=entry active=' in x for x in logs(mark)):
   result['event']=True;im=Image.open(io.BytesIO(adb('exec-out','screencap','-p',binary=True))).convert('RGB')
   if im.size!=(1600,720):raise RuntimeError('Unexpected display size')
   im.crop((0,75,1600,675)).save(a.output/'entry.png');break
 if not result['event']:raise RuntimeError('No entry splash')
 result['end_thermal']=thermal();result['passed']=True
except Exception as e:result['failure']=str(e);print('FAILED',e,flush=True)
finally:
 (a.output/'result.json').write_text(json.dumps(result,indent=2)+'\n')
 try:adb('shell','am','force-stop',app)
 except Exception:pass
if not result.get('passed'):raise SystemExit(1)
print('PASS splash emission and captured entry frame')
