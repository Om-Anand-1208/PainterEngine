#!/usr/bin/env python3
from pathlib import Path
import os, subprocess
root=Path('docs/evidence/m7b-foliage'); root.mkdir(parents=True,exist_ok=True)
for run in range(1,4):
 for name,asset,mode in [('standard','tree.glb','standard'),('opaque','tree-opaque.glb','standard'),('hybrid','tree.glb','hybrid'),('painterly','tree.glb','painterly')]:
  args=['./build/release/painter_engine','--frames','150','--benchmark','--asset','assets/demo/m7b-foliage-v3/'+asset,'--lighting','shadow','--art',mode,'--foliage-view','mid']
  path=root/f'bench-{name}-{run}.log'
  with path.open('w') as f:subprocess.run(args,env=dict(os.environ,SDL_VIDEO_DRIVER='wayland'),stdout=f,stderr=subprocess.STDOUT,check=True)
  print(path,flush=True)
