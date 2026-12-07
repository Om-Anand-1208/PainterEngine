from pathlib import Path
import os,subprocess,time
root=Path('docs/evidence/m7b-foliage-refine');root.mkdir(parents=True,exist_ok=True)
cases=[('tree',view,mode,'coverage') for view in ('close','mid','far','grazing') for mode in ('standard','hybrid','painterly')]
cases += [('tree','mid','standard','ordinary'),('courtyard','overview','standard','coverage'),('courtyard','close','standard','coverage')]
cases += [(name,'fit','standard','ordinary') for name in ('stone-old','stone-raw-control','stone-new')]
for asset,view,mode,policy in cases:
 name=f'{asset}-{view}-{mode}-{policy}';log=root/(name+'.log')
 args=['./build/debug/painter_engine','--asset',f'assets/demo/m7b-foliage-v4/{asset}.glb','--lighting','shadow','--art',mode,'--foliage-mips',policy]
 if view!='fit':args+=['--foliage-view' if asset=='tree' else '--courtyard-view',view]
 with log.open('w') as f:
  p=subprocess.Popen(['stdbuf','-oL',*args],env=dict(os.environ,SDL_VIDEO_DRIVER='x11',VK_LAYER_VALIDATE_SYNC='1'),stdout=f,stderr=subprocess.STDOUT)
  try:
   for _ in range(400):
    if 'Swapchain:' in log.read_text():break
    if p.poll() is not None:raise RuntimeError(log.read_text())
    time.sleep(.05)
   else:raise RuntimeError('window timeout: '+log.read_text())
   time.sleep(.4);win=subprocess.check_output(['./build/qa/window','Painter Engine','id'],text=True).strip();subprocess.run(['import','-window',win,str(root/(name+'.png'))],check=True,timeout=10);subprocess.run(['./build/qa/window','Painter Engine','close'],check=True,timeout=5)
   assert p.wait(timeout=10)==0 and '[Vulkan validation]' not in log.read_text(),log.read_text()
  finally:
   if p.poll() is None:p.terminate();p.wait(timeout=5)
 print(name,flush=True)
