"""Sanitized automated touch and Home/resume smoke checks for the exploration build."""
import argparse, io, json, re, subprocess, time
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('--adb',default='adb');p.add_argument('--output',required=True,type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
def adb(*cmd,binary=False):
 r=subprocess.run([a.adb,*cmd],capture_output=True,check=True,timeout=30).stdout
 return r if binary else r.decode(errors='replace')
def logs():return adb('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def foreground():return any('org.painterengine.mobile/' in x and ('mResumedActivity' in x or 'topResumedActivity' in x or 'ResumedActivity' in x) for x in adb('shell','dumpsys','activity','activities').splitlines())
def shot(name):
 if not foreground():raise RuntimeError('app not foreground')
 im=Image.open(io.BytesIO(adb('exec-out','screencap','-p',binary=True))).convert('RGB')
 if im.size!=(1600,720):raise RuntimeError('unexpected display size')
 im.crop((0,75,1600,675)).save(a.output/name)
def pose(line):
 m=re.search(r'view=(\w+) feet=([^ ]+) eye=([^ ]+) yaw=([^ ]+)',line)
 if not m:raise ValueError('missing pose')
 return {'view':m[1],'feet':m[2],'eye':m[3],'yaw':m[4]}
def wait_for(predicate,timeout=30):
 end=time.monotonic()+timeout
 while time.monotonic()<end:
  x=predicate()
  if x:return x
  time.sleep(.3)
 raise RuntimeError('timeout waiting for app state')
def current():return [x for x in logs() if 'PAINTER_' in x]
def tap(x,y):adb('shell','input','tap',str(x),str(y));time.sleep(.6)
result={'home_cycles':[]}
try:
 adb('shell','am','force-stop','org.painterengine.mobile')
 mark=time.time();adb('shell','am','start','-n','org.painterengine.mobile/.PainterActivity','--es','painter_scene','valley','--es','painter_run','interactive','--es','painter_explore','on')
 wait_for(lambda: foreground() and any('PAINTER_POSE event=first_frame' in x and float(x.split()[0])>=mark for x in current()))
 initial=[x for x in current() if 'PAINTER_POSE event=first_frame' in x and float(x.split()[0])>=mark][-1];result['initial_pose']=pose(initial);shot('third-person.png')
 tap(1424,166);shot('first-person.png'); toggle=[x for x in current() if 'PAINTER_POSE event=toggle' in x and float(x.split()[0])>=mark];result['first_view']=pose(toggle[-1]);
 if result['first_view']['view']!='first' or result['initial_pose']['feet']!=result['first_view']['feet']:raise RuntimeError('view switch did not preserve feet')
 tap(1424,166);adb('shell','input','swipe','208','547','208','460','900');tap(1424,166)
 toggle=[x for x in current() if 'PAINTER_POSE event=toggle' in x and float(x.split()[0])>=mark];result['after_move']=pose(toggle[-1]);shot('after-move.png')
 result['movement_changed_feet']=result['after_move']['feet']!=result['initial_pose']['feet']
 if not result['movement_changed_feet']:raise RuntimeError('injected joystick did not move')
 for i in range(5):
  pid=adb('shell','pidof','org.painterengine.mobile').strip(); t=time.time()
  adb('shell','input','keyevent','KEYCODE_HOME'); time.sleep(1.2)
  c1=sum('PAINTER_SUMMARY kind=wall' in x for x in current());time.sleep(1.2);c2=sum('PAINTER_SUMMARY kind=wall' in x for x in current())
  adb('shell','am','start','-n','org.painterengine.mobile/.PainterActivity')
  wait_for(lambda: foreground() and any('PAINTER_POSE event=first_frame' in x and float(x.split()[0])>t for x in current()),40)
  newpid=adb('shell','pidof','org.painterengine.mobile').strip(); lines=[x for x in current() if float(x.split()[0])>t]
  before=[pose(x) for x in lines if 'PAINTER_POSE event=surface_loss' in x];after=[pose(x) for x in lines if 'PAINTER_POSE event=first_frame' in x]
  cycle={'same_process':bool(pid and pid==newpid),'no_background_summary':c1==c2,'surface_loss_reported':bool(before),'pose_preserved':bool(before and after and before[-1]==after[-1]),'resume_s':round(time.time()-t,2)}
  result['home_cycles'].append(cycle);print('cycle',i+1,cycle,flush=True)
 tap(1152,166);result['reset_pose']=pose([x for x in current() if 'PAINTER_POSE event=reset' in x and float(x.split()[0])>=mark][-1]);result['reset_restored_spawn']=result['reset_pose']['feet']==result['initial_pose']['feet'];shot('reset.png')
 (a.output/'recovery-events.log').write_text('\n'.join(re.sub(r'^.*?(PAINTER_(?:RECOVERY|SESSION|POSE))',r'\1',x) for x in current() if float(x.split()[0])>=mark and any(v in x for v in ('PAINTER_RECOVERY','PAINTER_SESSION','PAINTER_POSE')))+'\n')
except Exception as e:result['failure']=str(e);print('FAILED',e,flush=True)
finally:
 try:adb('shell','input','keyevent','KEYCODE_HOME')
 except Exception:pass
 (a.output/'verify.json').write_text(json.dumps(result,indent=2)+'\n')
if 'failure' in result:raise SystemExit(1)
