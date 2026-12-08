#!/usr/bin/env python3
"""Build a 3m stone monument material coupon, identical geometry for both candidates.
It is NOT the art target, just an executable experiment for our current GLB subset.
"""
import argparse, json, hashlib
from pathlib import Path
import numpy as np
from PIL import Image
from mesh_v6 import Geometry, write_glb
from paint_relief import build as materials

def quad(g,pts):
    i=len(g.pos);g.pos.extend(pts);g.norm.extend([(0.,0.,1.)]*4);g.uv.extend([(0,1),(1,1),(1,0),(0,0)]);g.idx.extend([i,i+1,i+2,i,i+2,i+3])

def build(out,n=1024,seed=812,source=None):
    out.mkdir(parents=True,exist_ok=True);materials(out,n,seed,source)
    stone=Geometry();relief=Geometry();rng=np.random.default_rng(seed)
    # Stone courses with staggered joins and silhouette chips; avoid coplanar overlays.
    for row in range(7):
        yy=row*.47; edges=[-1.65,-.85,0,.85,1.65] if row%2==0 else [-1.65,-1.22,-.40,.40,1.22,1.65]
        for a,b in zip(edges,edges[1:]):
            inset=float(rng.uniform(.012,.025));front=float(rng.uniform(-.02,.015))
            stone.box(a+inset,b-inset,yy+.012,yy+.458,-.42,front,.026)
    # Real frame geometry supplies silhouette and cast shadows in Vulkan.
    for x in (-1.52,1.52):
        stone.box(x-.09,x+.09,.34,3.02,.016,.18,.02)
        for y in (.22,3.01):stone.box(x-.17,x+.17,y,y+.13,.018,.26,.025)
    for y in (.35,2.92):stone.box(-1.42,1.42,y,y+.12,.016,.20,.018)
    stone.box(-1.72,1.72,0,.20,-.55,.26,.04)
    # Separate face with exact UVs; the frame and panel cannot z-fight.
    quad(relief,[(-1.38,.50,.031),(1.38,.50,.031),(1.38,2.88,.031),(-1.38,2.88,.031)])
    meshes={'hero_masonry':(stone,'stone'),'hero_carving':(relief,'relief')};nodes=[(k,k,(0,0,0)) for k in meshes]
    result={}
    for key,tex in [('control','stone'),('neutral','relief-neutral'),('micro','relief-micro')]:
        mats={'stone':(Image.open(out/'stone.png').convert('RGB'),False),'relief':(Image.open(out/(tex+'.png')).convert('RGB'),False)}
        data=write_glb(meshes,nodes,mats);p=out/('hero-'+key+'.glb');p.write_bytes(data);result[key]=hashlib.sha256(data).hexdigest()
    meta={'draws':2,'triangles':sum(len(g.idx)//3 for g,_ in meshes.values()),'hashes':result,'height_m':3.278,'notes':'same geometry; base colour changes only'}
    (out/'hero.json').write_text(json.dumps(meta,indent=2)+'\n');return meta
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);p.add_argument('--size',type=int,default=1024);p.add_argument('--source',type=Path);a=p.parse_args();print(build(a.output,a.size,source=a.source))
