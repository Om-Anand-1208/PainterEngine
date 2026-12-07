from pathlib import Path
import os,subprocess
out=Path('docs/evidence/m7b-v6')
for run in range(1,4):
 for count in (1,8,32):
  for version in ('v5','v6'):
   asset=('tree.glb' if version=='v5' else 'v6-tree.glb') if count==1 else f'stress-{count}.glb';path=out/f'bench-{version}-{count}-{run}.log';args=['./build/release/painter_engine','--frames','150','--benchmark','--asset',f'assets/demo/m7b-foliage-{version}/{asset}','--lighting','shadow','--art','standard','--foliage-view','far','--foliage-mips','ordinary']
   with path.open('w') as f:subprocess.run(args,env=dict(os.environ,SDL_VIDEO_DRIVER='wayland'),stdout=f,stderr=subprocess.STDOUT,check=True)
   print(path,flush=True)
