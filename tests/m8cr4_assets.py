#!/usr/bin/env python3
"""Validate the generated R4 GLB shoreline and placement against drawn geometry."""
import math,sys,json
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools/assets'));sys.path.insert(0,str(root/'tools/art'))
from generate_m8a_terrain import unpack
from lake_profile import mesh_height,SURFACE
p=root/'assets/demo/m8c-r4/jungle-lake-r4.glb';d,raw=unpack(p.read_bytes());meshes={m['name']:m for m in d['meshes']}
def data(a,dtype,width):
 view=d['bufferViews'][a['bufferView']];offset=view.get('byteOffset',0)+a.get('byteOffset',0)
 return np.frombuffer(raw,dtype=dtype,count=a['count']*width,offset=offset).reshape(-1,width)
verts={}
for name in ('terrain_grass','terrain_sand','terrain_mountain'):
 prim=meshes[name]['primitives'][0];a=d['accessors'][prim['attributes']['POSITION']]
 for x,y,z in data(a,'<f4',3):verts[(round(float(x)*2),round(float(z)*2))]=float(y)
assert len(verts)==77*77

def drawn(x,z):
 i=min(75,math.floor((x+19)*2));j=min(75,math.floor((z+19)*2));x0=-19+i*.5;z0=-19+j*.5;u=(x-x0)*2;v=(z-z0)*2
 a,b,c,e=[verts[(round(xx*2),round(zz*2))] for xx,zz in ((x0,z0),(x0,z0+.5),(x0+.5,z0),(x0+.5,z0+.5))]
 return a+(c-a)*u+(b-a)*v if u+v<=1 else e+(b-e)*(1-u)+(c-e)*(1-v)
for i in range(96):
 a=math.tau*i/96;x=9.2*math.cos(a);z=7.59*math.sin(a)
 assert drawn(x,z)>SURFACE+.10,'visible water edge'
 for factor in (.6,.9,1.05,1.13):
  px=x*factor/1.15;pz=z*factor/1.15
  assert abs(drawn(px,pz)-mesh_height(px,pz))<1e-5,'mesh interpolation mismatch'
names=[n.get('name','') for n in d['nodes']]
assert sum(n.startswith('jungle-tree-') for n in names)==22*5+5*2
assert sum(n.startswith('jungle-plant-') for n in names)==48*2
assert {'lakebed_rocks','aquatic_plants','m8b_water_surface'}<=set(meshes)
assert sum(n.startswith('focal-ruin-vine') for n in names)==5
layout=json.loads((p.parent/'planting.json').read_text())
for i,q in enumerate(layout['trees']):
 node=next(n for n in d['nodes'] if n.get('name')==f'jungle-tree-{i}-'+('jungle_palm_trunk' if i%5==4 else 'trunk'))
 assert abs(node['translation'][0]-q['x'])<1e-6 and abs(node['translation'][2]-q['z'])<1e-6
 assert abs(node['translation'][1]-drawn(q['x'],q['z']))<1e-5
print('PASS R4 drawn shoreline, terrain interpolation, generated placements, lakebed and focal vines')
