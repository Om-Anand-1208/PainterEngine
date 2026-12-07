from pathlib import Path
import os,subprocess
root=Path('docs/evidence/m7b-foliage-refine')
for run in range(1,4):
 for count,asset in [(1,'tree.glb'),(8,'stress-8.glb'),(32,'stress-32.glb')]:
  for policy in ('ordinary','coverage'):
   path=root/f'bench-{count}-{policy}-{run}.log';args=['./build/release/painter_engine','--frames','150','--benchmark','--asset','assets/demo/m7b-foliage-v4/'+asset,'--lighting','shadow','--art','standard','--foliage-view','far','--foliage-mips',policy]
   with path.open('w') as f:subprocess.run(args,env=dict(os.environ,SDL_VIDEO_DRIVER='wayland'),stdout=f,stderr=subprocess.STDOUT,check=True)
   print(path,flush=True)
