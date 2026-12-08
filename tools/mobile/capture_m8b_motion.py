"""Capture a short redacted actual-device animation without system UI."""
import io,json,subprocess,time
from pathlib import Path
from PIL import Image,ImageChops
adb=str(Path.home()/'Android/Sdk/platform-tools/adb');out=Path('docs/evidence/m8b/motion');out.mkdir(parents=True,exist_ok=True)
def run(*args,binary=False):
 v=subprocess.run([adb,*args],capture_output=True,check=True,timeout=30).stdout
 return v if binary else v.decode(errors='replace')
def foreground():return any('org.painterengine.mobile/' in s and ('mResumedActivity' in s or 'topResumedActivity' in s or 'ResumedActivity' in s) for s in run('shell','dumpsys','activity','activities').splitlines())
frames=[];times=[]
try:
 run('shell','am','force-stop','org.painterengine.mobile')
 run('shell','am','start','-n','org.painterengine.mobile/.PainterActivity','--es','painter_scene','pool','--es','painter_run','interactive','--es','painter_explore','off','--es','painter_effects','all','--es','painter_daylight_style','anime')
 time.sleep(3)
 for i in range(5):
  if not foreground():raise RuntimeError('app not foreground')
  t=time.monotonic();im=Image.open(io.BytesIO(run('exec-out','screencap','-p',binary=True))).convert('RGB')
  if im.size!=(1600,720):raise RuntimeError('unexpected display')
  im=im.crop((0,75,1600,675));times.append(t);frames.append(im);time.sleep(.25)
 durations=[max(20,round((b-a)*1000)) for a,b in zip(times,times[1:])];durations.append(durations[-1])
 frames[0].save(out/'pool-animation.gif',save_all=True,append_images=frames[1:],duration=durations,loop=0,optimize=False)
 changed=[sum(v!=(0,0,0) for v in ImageChops.difference(a,b).getdata()) for a,b in zip(frames,frames[1:])]
 (out/'motion.json').write_text(json.dumps({'frames':len(frames),'interval_ms':durations[:-1],'adjacent_changed_pixels':changed,'scene':'pool','effects':'all','phase':'animated'},indent=2)+'\n')
 if not all(changed):raise RuntimeError('no animation changes')
 print('PASS continuous device animation:',changed)
finally:
 try:run('shell','input','keyevent','KEYCODE_HOME')
 except Exception:pass
