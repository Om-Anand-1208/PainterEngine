import os,subprocess,time
from pathlib import Path
root=Path('docs/evidence/m7b-v6');log=root/'x11-state-engine.log';helper='./build/qa/window-v6'
def action(*args):return subprocess.check_output([helper,'Painter Engine',*args],text=True).strip()
with log.open('w') as f:
 p=subprocess.Popen(['stdbuf','-oL','./build/debug/painter_engine','--asset','assets/demo/m7b-foliage-v6/v6-courtyard.glb','--foliage-mips','coverage','--lighting','shadow','--art','standard'],env=dict(os.environ,SDL_VIDEO_DRIVER='x11',VK_LAYER_VALIDATE_SYNC='1'),stdout=f,stderr=subprocess.STDOUT)
 try:
  for _ in range(300):
   if 'Swapchain:' in log.read_text():break
   if p.poll() is not None:raise RuntimeError(log.read_text())
   time.sleep(.05)
  print('initial',action('state'),flush=True);action('min');time.sleep(1);print('after minimize',action('state'),flush=True);action('restore');time.sleep(2);print('after restore',action('state'),flush=True);print('resumed', 'Presentation resumed' in log.read_text(),flush=True)
 finally:
  if p.poll() is None:p.terminate();p.wait(timeout=10)
