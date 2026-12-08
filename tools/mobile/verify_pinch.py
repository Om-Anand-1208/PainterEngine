import argparse,subprocess,time,io,json,re
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',type=Path,required=True);p.add_argument('--zoom',choices=('2','3'),default='2');a=p.parse_args()
adb=a.adb; out=a.output;out.mkdir(parents=True,exist_ok=True)
def run(*args,binary=False):
 p=subprocess.run([adb,*args],capture_output=True,check=True,timeout=30).stdout
 return p if binary else p.decode(errors='replace')
def logs():return run('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def foreground():return any('org.painterengine.mobile/' in x and ('mResumedActivity' in x or 'topResumedActivity' in x or 'ResumedActivity' in x) for x in run('shell','dumpsys','activity','activities').splitlines())
def shot(name):
 if not foreground():raise RuntimeError('not in foreground')
 im=Image.open(io.BytesIO(run('exec-out','screencap','-p',binary=True))).convert('RGB')
 if im.size!=(1600,720):raise RuntimeError('unexpected display')
 im.crop((0,75,1600,675)).save(out/name)
result={}
try:
 run('shell','am','force-stop','org.painterengine.mobile');mark=time.time()-2
 run('shell','am','start','-n','org.painterengine.mobile/.PainterActivity','--es','painter_scene','valley','--es','painter_run','interactive','--es','painter_explore','on','--es','painter_probe','spread3' if a.zoom=='3' else 'spread')
 end=time.monotonic()+30
 while time.monotonic()<end:
  lines=[x for x in logs() if re.match(r'^\s*\d+\.\d+',x) and float(x.split()[0])>=mark]
  if foreground() and any('PAINTER_POSE event=first_frame' in x for x in lines):break
  time.sleep(.1)
 else:raise RuntimeError('first frame missing')
 shot('pinch-before.png')
 end=time.monotonic()+20
 while time.monotonic()<end:
  lines=[x for x in logs() if re.match(r'^\s*\d+\.\d+',x) and float(x.split()[0])>=mark]
  zs=[x for x in lines if 'PAINTER_ZOOM ' in x]
  if zs and 'PAINTER_PROBE spread dispatched' in '\n'.join(lines):break
  time.sleep(.2)
 else:raise RuntimeError('instrumented pinch produced no zoom')
 factor=float(re.search(r'factor=([\d.]+)',zs[-1])[1]);fov=float(re.search(r'fov=([\d.]+)',zs[-1])[1]);result.update(factor=factor,fov=fov)
 if abs(factor-float(a.zoom))>0.05:raise RuntimeError('unexpected factor')
 shot('pinch-after.png')
 pid=run('shell','pidof','org.painterengine.mobile').strip();old=lines[-1];time.sleep(.5)
 run('shell','input','keyevent','KEYCODE_HOME');time.sleep(2);run('shell','am','start','-n','org.painterengine.mobile/.PainterActivity')
 end=time.monotonic()+35
 while time.monotonic()<end:
  ls=logs();lost=[x for x in ls if 'PAINTER_POSE event=surface_loss' in x and re.match(r'^\s*\d+\.\d+',x) and float(x.split()[0])>=mark];resumed=[x for x in ls if 'PAINTER_POSE event=first_frame' in x and re.match(r'^\s*\d+\.\d+',x) and float(x.split()[0])>=mark]
  if lost and len(resumed)>=2 and foreground():break
  time.sleep(.2)
 else:raise RuntimeError('surface recovery not observed')
 def pose(line):return line.split('PAINTER_POSE ',1)[1].split(' ',1)[1]
 result.update(same_process=pid==run('shell','pidof','org.painterengine.mobile').strip(),lost=pose(lost[-1]),resumed=pose(resumed[-1]))
 result['state_preserved']=result['lost']==result['resumed'];result['passed']=result['same_process'] and result['state_preserved']
 shot('pinch-recovered.png')
 if not result['passed']:raise RuntimeError('state was not retained')
except Exception as e:result['failure']=str(e);print('FAILED:',e,flush=True)
finally:
 (out/'pinch-probe.json').write_text(json.dumps(result,indent=2)+'\n')
 try:run('shell','input','keyevent','KEYCODE_HOME')
 except Exception:pass
if not result.get('passed'):raise SystemExit(1)
print('PASS Android multi-pointer event: '+a.zoom+'x optical zoom and same-process recovery')
