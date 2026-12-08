#!/usr/bin/env python3
"""Verify original hero geometry, deterministic regeneration and importer input."""
import contextlib,hashlib,io,sys,tempfile
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools/art'));sys.path.insert(0,str(root/'tasks/m8c_art_code'))
from m8c_hero import build
from cpu_preview import read_glb
with tempfile.TemporaryDirectory() as d:
 generated=Path(d)/'hero.glb'
 with contextlib.redirect_stdout(io.StringIO()):build(generated,iteration=2)
 expected=root/'assets/demo/m8c/hero-v2.glb'
 assert generated.read_bytes()==expected.read_bytes(), 'hero generation changed'
 groups,_=read_glb(generated)
 assert len(groups)==3
 triangles=0
 for (pos,norm,uv,idx,_),_ in groups:
  assert np.isfinite(pos).all() and np.isfinite(norm).all() and np.isfinite(uv).all()
  assert np.allclose(np.linalg.norm(norm,axis=1),1,atol=1e-5)
  assert idx.min()>=0 and idx.max()<len(pos)
  cross=np.cross(pos[idx[:,1]]-pos[idx[:,0]],pos[idx[:,2]]-pos[idx[:,0]])
  assert np.all(np.linalg.norm(cross,axis=1)>1e-9)
  assert np.all((cross*norm[idx[:,0]]).sum(1)>0)
  triangles+=len(idx)
 assert triangles==5832,triangles
 print('PASS reproducible hero, finite normals, winding and 5832 triangles',hashlib.sha256(generated.read_bytes()).hexdigest())
 corner=Path(d)/'corner.glb'
 with contextlib.redirect_stdout(io.StringIO()):build(corner,iteration=2,corner=True)
 assert corner.read_bytes()==(root/'assets/research/m8c-prototypes/corner-first.glb').read_bytes(), 'corner generation changed'
 groups,_=read_glb(corner)
 assert len(groups)==9
 for (pos,norm,uv,idx,_),_ in groups:
  assert np.isfinite(pos).all() and np.isfinite(norm).all() and np.isfinite(uv).all()
  assert np.allclose(np.linalg.norm(norm,axis=1),1,atol=1e-5)
  assert idx.min()>=0 and idx.max()<len(pos)
  assert np.all(np.linalg.norm(np.cross(pos[idx[:,1]]-pos[idx[:,0]],pos[idx[:,2]]-pos[idx[:,0]]),axis=1)>1e-9)
 print('PASS reproducible experimental corner and valid finite triangle data')
