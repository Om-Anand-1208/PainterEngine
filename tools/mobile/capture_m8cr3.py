#!/usr/bin/env python3
"""Capture only the running PainterEngine window on an authorized Android device."""
import argparse,io,json,re,subprocess,time
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
app='org.painterengine.mobile';results=[]
def adb(*args,binary=False):
 r=subprocess.run([a.adb,*args],capture_output=True,check=True,timeout=30).stdout;return r if binary else r.decode(errors='replace')
def safe():
 t=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M);s=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice'))
 if not t or not s or int(t[1])>=400 or int(s[1])>=3:raise RuntimeError('Thermal status missing or unsafe')
def logs():return adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def fg():return any(app+'/' in x and ('mResumedActivity' in x or 'topResumedActivity' in x) for x in adb('shell','dumpsys','activity','activities').splitlines())
try:
 for sky in ('analytic','painted'):
  safe();adb('shell','am','force-stop',app);before=set(x for x in logs() if 'PAINTER_BOOT ' in x)
  adb('shell','am','start','-n',app+'/.PainterActivity','--es','painter_scene','m8cr3-corner','--es','painter_run','interactive','--es','painter_explore','on','--es','painter_quality','medium','--es','painter_daylight_style','anime','--es','painter_effects','all','--es','painter_sky',sky,'--es','painter_phase','0','--es','painter_fps_cap','30')
  for _ in range(160):
   lines=logs();boot=[i for i,x in enumerate(lines) if 'PAINTER_BOOT ' in x and x not in before]
   if boot and fg() and any('first_frame' in x for x in lines[boot[-1]:]) and any('PAINTER_SCALE requested=' in x for x in lines[boot[-1]:]):break
   time.sleep(.25)
  else:raise RuntimeError('No foreground rendered frame')
  time.sleep(.5);safe()
  if not fg():raise RuntimeError('Foreground lost')
  im=Image.open(io.BytesIO(adb('exec-out','screencap','-p',binary=True))).convert('RGB')
  if im.size!=(1600,720):raise RuntimeError('Unexpected capture dimensions')
  name=sky+'.png';im.crop((0,75,1600,675)).save(a.output/name);results.append({'sky':sky,'image':name,'quality':'medium','thermal':'within bounds'})
  print('captured',sky,flush=True)
finally:
 (a.output/'captures.json').write_text(json.dumps(results,indent=2)+'\n')
 try:adb('shell','am','force-stop',app)
 except Exception:pass
