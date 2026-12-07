from pathlib import Path
import os,subprocess,time
root=Path('docs/evidence/m7b-v6');root.mkdir(parents=True,exist_ok=True)
assets={'v5':Path('assets/demo/m7b-foliage-v5/tree.glb'),'v6':Path('assets/demo/m7b-foliage-v6/v6-tree.glb')}
cases=[]
for name,asset in assets.items():
 for view in ('close','mid','far','grazing','front','side','back'):cases.append((f'{name}-tree-{view}',asset,['--foliage-view',view],['--art','standard','--foliage-mips','ordinary']))
for name,asset in [('v5',Path('assets/demo/m7b-foliage-v5/courtyard.glb')),('v6',Path('assets/demo/m7b-foliage-v6/v6-courtyard.glb'))]:
 for view in ('eye','overview','close'):cases.append((f'{name}-courtyard-{view}',asset,['--courtyard-view',view],['--art','standard','--foliage-mips','ordinary']))
for name,asset in [('historical',Path('assets/demo/m7b-foliage-v4/stone-old.glb')),('cc0-raw-control',Path('assets/demo/m7b-foliage-v4/stone-raw-control.glb')),('v5-stone',Path('assets/demo/m7b-foliage-v5/stone-v5.glb')),('v6-stone',Path('assets/demo/m7b-foliage-v6/stone-wall.glb'))]:cases.append((name,asset,[],['--art','standard','--foliage-mips','ordinary']))
for mode in ('hybrid','painterly'):cases.append((f'v6-tree-mid-{mode}',assets['v6'],['--foliage-view','mid'],['--art',mode,'--foliage-mips','ordinary']))
cases.append(('v6-tree-mid-coverage',assets['v6'],['--foliage-view','mid'],['--art','standard','--foliage-mips','coverage']))
for name,asset,view,flags in cases:
 log=root/(name+'.log');args=['./build/debug/painter_engine','--asset',str(asset),'--lighting','shadow',*flags,*view]
 with log.open('w') as f:
  p=subprocess.Popen(['stdbuf','-oL',*args],env=dict(os.environ,SDL_VIDEO_DRIVER='x11',VK_LAYER_VALIDATE_SYNC='1'),stdout=f,stderr=subprocess.STDOUT)
  try:
   for _ in range(400):
    if 'Swapchain:' in log.read_text():break
    if p.poll() is not None:raise RuntimeError(log.read_text())
    time.sleep(.05)
   else:raise RuntimeError('window timeout '+log.read_text())
   time.sleep(.4);win=subprocess.check_output(['./build/qa/window','Painter Engine','id'],text=True).strip();subprocess.run(['import','-window',win,str(root/(name+'.png'))],check=True,timeout=10);subprocess.run(['./build/qa/window','Painter Engine','close'],check=True,timeout=5);assert p.wait(timeout=10)==0 and '[Vulkan validation]' not in log.read_text()
  finally:
   if p.poll() is None:p.terminate();p.wait(timeout=5)
 print(name,flush=True)
