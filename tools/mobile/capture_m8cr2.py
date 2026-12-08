#!/usr/bin/env python3
"""Capture the M8C-R2 material controls on the authorized device, without device IDs."""
import argparse,io,json,re,subprocess,time
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',type=Path,required=True);p.add_argument('--scene',action='append',choices=('rock-raw','rock-current','rock-anime','wood-raw','wood-current','wood-anime'));a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False)
app='org.painterengine.mobile'
def adb(*x,binary=False):
 out=subprocess.run([a.adb,*x],check=True,capture_output=True,timeout=30).stdout
 return out if binary else out.decode(errors='replace')
def safe():
 battery=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M)
 status=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice'))
 if not battery or not status or int(battery[1])>=400 or int(status[1])>=3:raise RuntimeError('thermal check failed or unsafe')
def logs():return adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def foreground():return any(app+'/' in x and ('mResumedActivity' in x or 'topResumedActivity' in x or 'ResumedActivity' in x) for x in adb('shell','dumpsys','activity','activities').splitlines())
result=[]
try:
 for tier in (a.scene or ('rock-raw','rock-current','rock-anime','wood-raw','wood-current','wood-anime')):
  safe();adb('shell','am','force-stop',app);before=set(x for x in logs() if 'PAINTER_BOOT ' in x)
  adb('shell','am','start','-n',app+'/.PainterActivity','--es','painter_scene','m8cr2-'+tier,'--es','painter_run','interactive','--es','painter_explore','off','--es','painter_quality','medium','--es','painter_daylight_style','anime','--es','painter_effects','clouds','--es','painter_phase','0')
  for _ in range(160):
   lines=logs();boot=[i for i,x in enumerate(lines) if 'PAINTER_BOOT ' in x and x not in before]
   if boot and foreground() and any('first_frame' in x for x in lines[boot[-1]:]) and any('PAINTER_SCALE requested=' in x for x in lines[boot[-1]:]):break
   time.sleep(.25)
  else:raise RuntimeError('no foreground rendered frame')
  time.sleep(.5);safe()
  if not foreground():raise RuntimeError('foreground lost')
  im=Image.open(io.BytesIO(adb('exec-out','screencap','-p',binary=True))).convert('RGB')
  if im.size!=(1600,720):raise RuntimeError('unexpected surface size')
  name=tier+'.png';im.crop((0,75,1600,675)).save(a.output/name)
  result.append({'preset':'medium','scene':tier,'image':name,'scale':next(x.split('PAINTER_SCALE ',1)[1] for x in reversed(lines[boot[-1]:]) if 'PAINTER_SCALE requested=' in x)})
  print('captured',tier,flush=True)
finally:
 (a.output/'captures.json').write_text(json.dumps(result,indent=2)+'\n')
 try:adb('shell','am','force-stop',app)
 except Exception:pass
