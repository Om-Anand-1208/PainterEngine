import io,re,subprocess,time,json
from pathlib import Path
from PIL import Image
adb=str(Path.home()/'Android/Sdk/platform-tools/adb');out=Path('docs/evidence/m8b');out.mkdir(parents=True,exist_ok=True)
def run(*x,binary=False):
 r=subprocess.run([adb,*x],capture_output=True,check=True,timeout=30).stdout
 return r if binary else r.decode(errors='replace')
def logs():return run('logcat','-d','-v','epoch','-s','PainterEngine:I','*:S').splitlines()
def foreground():return any('org.painterengine.mobile/' in s and ('mResumedActivity' in s or 'topResumedActivity' in s or 'ResumedActivity' in s) for s in run('shell','dumpsys','activity','activities').splitlines())
results=[]
try:
 for mode,phase,label in [('off','0','off'),('clouds','0','clouds'),('water','0','water'),('all','0','all'),('all','0.2','all-phase-02')]:
  run('shell','am','force-stop','org.painterengine.mobile');before=set(x for x in logs() if 'PAINTER_BOOT ' in x)
  run('shell','am','start','-n','org.painterengine.mobile/.PainterActivity','--es','painter_scene','pool','--es','painter_run','interactive','--es','painter_explore','off','--es','painter_effects',mode,'--es','painter_daylight_style','anime','--es','painter_phase',phase)
  end=time.monotonic()+30
  while time.monotonic()<end:
   lines=logs();boots=[x for x in lines if 'PAINTER_BOOT ' in x and x not in before]
   if boots and foreground() and any('PAINTER_SURFACE ' in x for x in lines[lines.index(boots[-1]):]):break
   time.sleep(.2)
  else:raise RuntimeError('startup failed '+mode)
  time.sleep(1)
  if not foreground():raise RuntimeError('foreground lost')
  im=Image.open(io.BytesIO(run('exec-out','screencap','-p',binary=True))).convert('RGB')
  if im.size!=(1600,720):raise RuntimeError('unexpected size')
  im.crop((0,75,1600,675)).save(out/f'pool-{label}.png');results.append({'mode':mode,'phase':phase,'image':label});print('captured',label,flush=True)
finally:
 (out/'pool-captures.json').write_text(json.dumps({'captured':results,'style':'anime'},indent=2)+'\n')
 run('shell','input','keyevent','KEYCODE_HOME')
