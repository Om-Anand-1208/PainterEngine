#!/usr/bin/env python3
import hashlib, importlib.util, math, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1]; script=root/'tools/assets/generate_m7b_foliage.py'; expected=root/'assets/demo/m7b-foliage-v3'
spec=importlib.util.spec_from_file_location('foliage',script);module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
g=module.geometry(817)
for name,mesh in g.items():
 assert len(mesh.idx)%3==0 and len(mesh.pos)==len(mesh.norm)==len(mesh.uv)
 for seq in (mesh.pos,mesh.norm,mesh.uv): assert all(math.isfinite(v) for point in seq for v in point)
 assert all(0<=i<len(mesh.pos) for i in mesh.idx)
 for i in range(0,len(mesh.idx),3):
  a,b,c=(mesh.pos[mesh.idx[i+j]] for j in range(3));ab=module.kit.sub(b,a);ac=module.kit.sub(c,a);n=module.kit.cross(ab,ac)
  assert sum(x*x for x in n)>1e-16, name
  if name.endswith('cards'):
   assert sum(n[j]*mesh.norm[mesh.idx[i]][j] for j in range(3))>0, name
 if name.endswith('cards'):
  for i in range(0,len(mesh.uv),4):
   uv=mesh.uv[i:i+4];assert all(0<=u<=1 and 0<=v<=1 for u,v in uv)
   assert len({(int(u*4),int(v*4)) for u,v in uv})==1
atlas=module.atlas(817);alpha=atlas.getchannel('A');assert alpha.getextrema()==(0,255);assert sum(v>=128 for v in alpha.get_flattened_data())>100000
for row in range(4):
 for col in range(4):
  for y in range(256):
   for x in range(256):
    if x<12 or y<12 or x>=244 or y>=244: assert alpha.getpixel((col*256+x,row*256+y))==0
with tempfile.TemporaryDirectory() as d:
 subprocess.run([sys.executable,str(script),'--output',d],check=True,stdout=subprocess.DEVNULL)
 for p in expected.iterdir():
  if p.is_file():assert hashlib.sha256(p.read_bytes()).digest()==hashlib.sha256((Path(d)/p.name).read_bytes()).digest(),p.name
 for name in ('tree.glb','tree-opaque.glb','vine.glb','courtyard.glb'):subprocess.run([sys.argv[1],str(Path(d)/name)],check=True,stdout=subprocess.DEVNULL)
print('determinism, alpha gutters, UV cells, finite nondegenerate geometry and card winding, production GLB import passed')
