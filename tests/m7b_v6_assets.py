#!/usr/bin/env python3
"""Standalone reproducibility and mesh/material checks; not the C++ GLB importer."""
import argparse,hashlib,json,subprocess,sys,tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from m7b_v6_cpu_preview import read_glb
from m7b_v6_reference_eval import self_test

def verify(folder):
    manifest=json.loads((folder/'manifest.json').read_text())
    for name,sha in manifest.items():assert hashlib.sha256((folder/name).read_bytes()).hexdigest()==sha,name
    for path in sorted(folder.glob('*.glb')):
        items,materials=read_glb(path);tri=0
        for (p,n,uv,t,mat),tr in items:
            assert np.isfinite(p).all() and np.isfinite(n).all() and np.isfinite(uv).all() and np.isfinite(tr).all()
            assert np.all(np.linalg.norm(n,axis=1)>.99) and np.all(np.linalg.norm(n,axis=1)<1.01)
            assert len(t) and t.max()<len(p)
            cr=np.cross(p[t[:,1]]-p[t[:,0]],p[t[:,2]]-p[t[:,0]]);assert (np.linalg.norm(cr,axis=1)>1e-10).all();assert (np.einsum('ij,ij->i',cr,n[t[:,0]])>0).all()
            if materials[mat][1]:assert uv.min()>=0 and uv.max()<=1
            tri+=len(t)
        print(path.name,'items',len(items),'triangles',tri,'finite + winding PASS')
    for p in folder.glob('v6-sprig*.png'):
        a=np.asarray(Image.open(p))[:,:,3];assert a.shape==(256,256) and not(a[:5].any() or a[-5:].any() or a[:,:5].any() or a[:,-5:].any());assert .20<(a>=128).mean()<.50
    metrics=json.loads((folder/'metrics.json').read_text())
    assert metrics['v6']['major_collars']>0 and metrics['v6']['max_anchor_error']<=.041
    tree,_=read_glb(folder/'v6-tree.glb');vertices,_,_,triangles,_=tree[0][0]
    # Exact duplicate faces are rejected; this is not a general manifold/intersection proof.
    face_keys=[tuple(sorted(tuple(round(float(q),6) for q in vertices[index]) for index in tri)) for tri in triangles]
    assert len(face_keys)==len(set(face_keys)),'duplicate trunk triangles'
    print('manifest, gutters, collar count, anchor bound, exact duplicate faces PASS')
if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('folder',type=Path);ap.add_argument('--regenerate',action='store_true');ap.add_argument('--probe',type=Path);a=ap.parse_args();verify(a.folder);self_test()
    if a.probe:
        for path in sorted(a.folder.glob('*.glb')):subprocess.run([str(a.probe),str(path)],check=True,stdout=subprocess.DEVNULL)
        print('production GLB importer PASS')
    if a.regenerate:
        with tempfile.TemporaryDirectory() as tmp:
            subprocess.run([sys.executable,str(Path(__file__).resolve().parents[1]/'tools/assets/generate_m7b_v6.py'),'--output',tmp],check=True,stdout=subprocess.DEVNULL);verify(Path(tmp));assert (Path(tmp)/'manifest.json').read_bytes()==(a.folder/'manifest.json').read_bytes();print('repeated generation exact manifest PASS')
