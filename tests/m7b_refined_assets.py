#!/usr/bin/env python3
import hashlib,importlib.util,math,subprocess,sys,tempfile
from pathlib import Path
from PIL import Image
root=Path(__file__).resolve().parents[1];script=root/'tools/assets/generate_m7b_refined.py';expected=root/'assets/demo/m7b-foliage-v4'
spec=importlib.util.spec_from_file_location('refined',script);mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
for name,mesh in {**mod.tree(817),**mod.vines(817),'moss':mod.moss(817)}.items():
 assert len(mesh.idx)%3==0 and len(mesh.pos)==len(mesh.norm)==len(mesh.uv)
 assert all(math.isfinite(v) for seq in (mesh.pos,mesh.norm,mesh.uv) for p in seq for v in p)
 assert all(0<=i<len(mesh.pos) for i in mesh.idx)
 if name.startswith('leaf') or name.startswith('vine') and name!='vine_stem':
  for i in range(0,len(mesh.idx),3):
   a,b,c=(mesh.pos[mesh.idx[i+j]] for j in range(3));normal=mod.kit.cross(mod.kit.sub(b,a),mod.kit.sub(c,a));assert sum(normal[j]*mesh.norm[mesh.idx[i]][j] for j in range(3))>0
for i in range(4):
 im=Image.open(expected/f'sprig-{i}.png');assert im.size==(256,256) and im.mode=='RGBA';pixels=im.get_flattened_data();assert any(a==0 and (r or g or b) for r,g,b,a in pixels) and any(a>=128 for _,_,_,a in pixels)
with tempfile.TemporaryDirectory() as d:
 subprocess.run([sys.executable,str(script),'--output',d],check=True,stdout=subprocess.DEVNULL)
 for p in expected.iterdir():assert hashlib.sha256(p.read_bytes()).digest()==hashlib.sha256((Path(d)/p.name).read_bytes()).digest(),p.name
 for p in Path(d).glob('*.glb'):subprocess.run([sys.argv[1],str(p)],check=True,stdout=subprocess.DEVNULL)
print('PASS deterministic v4 outputs, imported GLBs, finite geometry, sprite winding and transparent RGB')
