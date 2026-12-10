#!/usr/bin/env python3
"""Capture matched R4 material previews from the Android Vulkan application."""
import argparse,io,json,re,subprocess,time
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',type=Path,required=True);p.add_argument('--wind-study',action='store_true');a=p.parse_args();a.output.mkdir(parents=True,exist_ok=False);app='org.painterengine.mobile';result={'styles':{}}
def adb(*args,binary=False):
 out=subprocess.run([a.adb,*args],capture_output=True,check=True,timeout=30).stdout
 return out if binary else out.decode(errors='replace')
def thermal():
 b=re.search(r'^\s*temperature:\s*(\d+)',adb('shell','dumpsys','battery'),re.M);t=re.search(r'Thermal Status:\s*(\d+)',adb('shell','dumpsys','thermalservice'))
 if not b or not t or int(b[1])>=400 or int(t[1])>=3:raise RuntimeError('Missing or unsafe thermal state')
 return {'battery_c':int(b[1])/10,'status':int(t[1])}
def logs(mark):
 return [x for x in adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines() if re.match(r'^\s*\d+\.\d+',x) and float(x.split()[0])>=mark]
try:
 result['start_thermal']=thermal()
 for label in (('calm','breeze','windy') if a.wind_study else ('legacy','clear','jade','bright')):
  style='clear' if a.wind_study else label
  wind=label if a.wind_study else 'breeze'
  thermal();adb('shell','am','force-stop',app);mark=time.time()
  adb('shell','am','start','-n',app+'/.PainterActivity','--es','painter_scene','jungle-r4','--es','painter_run','interactive','--es','painter_explore','on','--es','painter_quality','medium','--es','painter_fps_cap','30','--es','painter_phase',('0.2' if a.wind_study else '0'),'--es','painter_water_style',style,'--es','painter_wind',wind)
  deadline=time.monotonic()+60
  while time.monotonic()<deadline:
   events=logs(mark)
   if any('PAINTER_POSE event=first_frame' in x for x in events) and any('PAINTER_WATER_STYLE style='+style+' wind='+wind in x for x in events):break
   time.sleep(.3)
  else:raise RuntimeError('Missing first frame or style event for '+style)
  time.sleep(1)
  fg=adb('shell','dumpsys','activity','activities')
  if app+'/' not in fg or 'topResumedActivity' not in fg:raise RuntimeError('App lost foreground')
  im=Image.open(io.BytesIO(adb('exec-out','screencap','-p',binary=True))).convert('RGB')
  if im.size!=(1600,720):raise RuntimeError('Unexpected screenshot dimensions')
  im.crop((0,75,1600,675)).save(a.output/(label+'.png'))
  result['styles'][label]={'first_frame':True,'style_event':True}
 result['end_thermal']=thermal();result['passed']=True
except Exception as e:result['failure']=str(e);print('FAILED',e,flush=True)
finally:
 (a.output/'result.json').write_text(json.dumps(result,indent=2)+'\n')
 try:adb('shell','am','force-stop',app)
 except Exception:pass
if not result.get('passed'):raise SystemExit(1)
print('PASS matched R4 water style captures')
