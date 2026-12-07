from pathlib import Path
import os,subprocess as sp,time
root=Path('docs/evidence/m7b-foliage');root.mkdir(parents=True,exist_ok=True)
for name,asset,mode,extra in [(f'v3-tree-{view}-{mode}', 'tree.glb',mode,['--foliage-view',view]) for view in ('close','mid','far','grazing') for mode in ('standard','hybrid','painterly')] + [('v3-tree-mid-opaque','tree-opaque.glb','standard',['--foliage-view','mid']),('v3-courtyard','courtyard.glb','standard',['--courtyard-view','overview']),('v3-courtyard-close','courtyard.glb','standard',['--courtyard-view','close']),('v3-courtyard-hybrid','courtyard.glb','hybrid',['--courtyard-view','overview']),('v3-courtyard-painterly','courtyard.glb','painterly',['--courtyard-view','overview'])]:
 log=root/(name+'.log');args=['./build/debug/painter_engine','--asset','assets/demo/m7b-foliage-v3/'+asset,'--lighting','shadow','--art',mode,*extra]
 with log.open('w') as f:
  p=sp.Popen(['stdbuf','-oL',*args],env=dict(os.environ,SDL_VIDEO_DRIVER='x11',VK_LAYER_VALIDATE_SYNC='1'),stdout=f,stderr=sp.STDOUT)
  try:
   for i in range(160):
    if 'Swapchain:' in log.read_text():break
    if p.poll() is not None:raise RuntimeError(log.read_text())
    time.sleep(.05)
   time.sleep(.5);win=sp.check_output(['./build/qa/window','Painter Engine','id'],text=True).strip()
   sp.run(['import','-window',win,str(root/(name+'.png'))],check=True,timeout=10)
   sp.run(['./build/qa/window','Painter Engine','close'],check=True,timeout=5)
   assert p.wait(timeout=10)==0 and '[Vulkan validation]' not in log.read_text()
  finally:
   if p.poll() is None:p.terminate();p.wait(timeout=5)
 print(name,flush=True)
