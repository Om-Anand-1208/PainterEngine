#!/usr/bin/env python3
"""Original small pool courtyard. All dimensions are metres, y up. No downloads."""
import argparse,json,hashlib
from pathlib import Path
import numpy as np
from PIL import Image
from kit_m7a import Geometry,make_kit
from mesh_v6 import write_glb

def tile(base, grout,seed):
    rng=np.random.default_rng(seed);y,x=np.mgrid[:256,:256];u=x/256;v=y/256
    noise=1.4*np.sin(2*np.pi*(3*u+2*v))+1.1*np.cos(2*np.pi*(7*u-3*v))+rng.normal(0,.6,x.shape)
    edge=np.minimum(np.minimum(x%64,63-x%64),np.minimum(y%64,63-y%64));color=np.array(base)[None,None,:]+noise[...,None]
    color=np.where((edge<1)[...,None],grout,color);return Image.fromarray(np.clip(color,0,255).astype('uint8'),'RGB')
def water_texture():
    y,x=np.mgrid[:128,:128];v=.5*np.sin(2*np.pi*(x+2*y)/128)+.5*np.cos(2*np.pi*(3*x-y)/128)
    return Image.fromarray(np.clip(np.array([62,164,179])+v[...,None]*np.array([4,7,9]),0,255).astype('uint8'),'RGB')
def generate(out):
    out.mkdir(parents=True,exist_ok=True)
    mats={'deck':(tile([222,218,203],[182,183,172],42),False),'basin':(tile([104,184,183],[65,133,143],81),False),'trim':(tile([238,227,202],[220,212,191],12),False),'water':(water_texture(),False)}
    meshes={};nodes=[]
    def add(name,g,mat,t=(0,0,0)):
        meshes[name]=(g,mat);nodes.append((name,name,t))
    g=Geometry()
    # Deck ring with no floor under the water. Top y=0. Adjacent shared sides are internal.
    for b in [(-6,6,-.25,0,2.3,6),(-6,6,-.25,0,-6,-2.3),(-6,-3.3,-.25,0,-2.3,2.3),(3.3,6,-.25,0,-2.3,2.3)]:g.box(*b)
    add('floor_pool_deck',g,'deck')
    g=Geometry();g.box(-3.3,3.3,-1.2,-1.0,-2.3,2.3)
    for b in [(-3.3,3.3,-1,0,-2.3,-2.16),(-3.3,3.3,-1,0,2.16,2.3),(-3.3,-3.16,-1,0,-2.16,2.16),(3.16,3.3,-1,0,-2.16,2.16)]:g.box(*b)
    add('basin',g,'basin')
    g=Geometry();g.face([(-3.16,-.28,-2.16),(-3.16,-.28,2.16),(3.16,-.28,2.16),(3.16,-.28,-2.16)],(0,-1,0));add('m8b_water_surface',g,'water')
    kit=make_kit(42);meshes['column']=(kit['pillar'],'trim');meshes['arch']=(kit['arch'],'trim')
    for i,x in enumerate([-5.,-2.5,2.5,5.]):nodes.append((f'column_{i}','column',(x,0,-4.8)))
    nodes.append(('central_arch','arch',(0,0,-4.8)))
    g=Geometry();g.box(-6,6,0,.38,-6,-5.7);g.box(-6,-5.7,0,.38,-5.7,6);g.box(5.7,6,0,.38,-5.7,6);add('parapet',g,'trim')
    data=write_glb(meshes,nodes,mats);(out/'pool-courtyard.glb').write_bytes(data)
    meta={'sha256':hashlib.sha256(data).hexdigest(),'draw_items':len(nodes),'triangles':sum(len(meshes[m][0].idx)//3 for _,m,_ in nodes),'water_mesh':'m8b_water_surface','walkable_mesh':'floor_pool_deck','spawn':[0,0,4.5],'obstacles':[[-6,0,-6,6,.38,-5.7],[-6,0,-5.7,-5.7,.38,6],[5.7,0,-5.7,6,.38,6],[-5.36,0,-5.16,-4.64,2.8,-4.44],[-2.86,0,-5.16,-2.14,2.8,-4.44],[2.14,0,-5.16,2.86,2.8,-4.44],[4.64,0,-5.16,5.36,2.8,-4.44],[-1.73,0,-5.12,-1.27,2,-4.48],[1.27,0,-5.12,1.73,2,-4.48]]}
    (out/'pool-metadata.json').write_text(json.dumps(meta,indent=2)+'\n');print(json.dumps(meta));return data
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);generate(p.parse_args().output)
