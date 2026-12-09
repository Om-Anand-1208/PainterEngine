#!/usr/bin/env python3
"""Structural checks for the generated, explorable jungle lake."""
import sys
import numpy as np
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools/assets'))
from generate_m8a_terrain import unpack
p=ROOT/'assets/demo/m8c-r3/jungle-lake.glb';d,raw=unpack(p.read_bytes());nodes=d['nodes'];names=[n.get('name','') for n in nodes]
assert sum(n.startswith('jungle-tree-') for n in names)==27*5
assert sum(n.startswith('jungle-plant-') for n in names)==16*2
meshes={m['name']:m for m in d['meshes']}
assert {'terrain_grass','terrain_sand','terrain_mountain','m8b_water_surface'} <= set(meshes)
water=meshes['m8b_water_surface']['primitives'][0];assert d['materials'][water['material']].get('alphaMode','OPAQUE')=='OPAQUE'
access=d['accessors'][meshes['terrain_sand']['primitives'][0]['attributes']['POSITION']]
assert access['min'][1]<-2.8 and access['max'][1]>-.2
ground=meshes['terrain_grass']['primitives'][0];pos=d['accessors'][ground['attributes']['POSITION']];idx=d['accessors'][ground['indices']]
def data(a,dtype,width):
 view=d['bufferViews'][a['bufferView']];offset=view.get('byteOffset',0)+a.get('byteOffset',0)
 return np.frombuffer(raw,dtype=dtype,count=a['count']*width,offset=offset).reshape(-1,width)
points=data(pos,'<f4',3);indices=data(idx,'<u4',1).reshape(-1,3);heights=[]
for a,b,c in points[indices]:
 u=np.array([b[0]-a[0],b[2]-a[2]]);v=np.array([c[0]-a[0],c[2]-a[2]]);q=np.array([-a[0],12-a[2]]);den=u[0]*v[1]-u[1]*v[0]
 if abs(den)<1e-8:continue
 x=(q[0]*v[1]-q[1]*v[0])/den;y=(u[0]*q[1]-u[1]*q[0])/den
 if x>=-1e-5 and y>=-1e-5 and x+y<=1.00001:heights.append(a[1]+x*(b[1]-a[1])+y*(c[1]-a[1]))
assert heights and -2<=max(heights)<=2, 'spawn outside initial floor query range'
mask=[m for m in d['materials'] if m.get('name')=='anime_leaf_cutout'];assert len(mask)==1 and mask[0]['alphaMode']=='MASK' and mask[0]['doubleSided']
assert len(nodes)==173
print('PASS authored lakebed, valid shore spawn, 27 trees, 16 curved-leaf plants, water and MASK material')
