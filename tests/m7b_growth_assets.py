#!/usr/bin/env python3
import hashlib,importlib.util,math,subprocess,sys,tempfile
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[1];script=root/'tools/assets/generate_m7b_growth.py';expected=root/'assets/demo/m7b-foliage-v5'
spec=importlib.util.spec_from_file_location('growgen',script);g=importlib.util.module_from_spec(spec);spec.loader.exec_module(g)
graph=g.growth.generate(817);g.growth.validate(graph);paths,mapping=g.chains(graph)
assert len(paths)<len(graph['positions'])-1
for card in graph['cards']:
 path=paths[mapping[card['edge']]];point=g.project(card['anchor'],path,graph['positions']);assert np.linalg.norm(point-np.asarray(card['anchor']))<=.041
meshes={**g.tree(817,1.2),**g.vine(817),'moss':g.moss_mesh(817)}
for name,mesh in meshes.items():
 assert len(mesh.idx)%3==0 and len(mesh.pos)==len(mesh.norm)==len(mesh.uv)
 assert all(math.isfinite(v) for seq in (mesh.pos,mesh.norm,mesh.uv) for p in seq for v in p)
 assert all(0<=i<len(mesh.pos) for i in mesh.idx)
 for i in range(0,len(mesh.idx),3):
  a,b,c=(np.asarray(mesh.pos[mesh.idx[i+j]]) for j in range(3));normal=np.cross(b-a,c-a);assert np.linalg.norm(normal)>1e-10
  assert np.dot(normal,np.asarray(mesh.norm[mesh.idx[i]]))>0,(name,i)
assert (expected/'sprig-2.png').read_bytes()!=(root/'assets/demo/m7b-foliage-v4/sprig-2.png').read_bytes()
with tempfile.TemporaryDirectory() as d:
 subprocess.run([sys.executable,str(script),'--output',d],check=True,stdout=subprocess.DEVNULL)
 for p in expected.iterdir():assert hashlib.sha256(p.read_bytes()).digest()==hashlib.sha256((Path(d)/p.name).read_bytes()).digest(),p.name
 for p in Path(d).glob('*.glb'):subprocess.run([sys.argv[1],str(p)],check=True,stdout=subprocess.DEVNULL)
print('PASS: finite meshes, outward winding, bounded reprojection, determinism and GLB importer')
