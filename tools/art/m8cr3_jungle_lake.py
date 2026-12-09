#!/usr/bin/env python3
"""Deterministic 38 m jungle-lake scene using original geometry and credited local assets."""
import copy,hashlib,json,math,random,sys
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tasks/m8c_art_code'));sys.path.insert(0,str(ROOT/'tools/assets'))
from mesh_v6 import Geometry,write_glb
from generate_m8a_terrain import merge,unpack,pack
rng=random.Random(12039)
def clean(im,mode):
 im=im.convert(mode);return Image.frombytes(mode,im.size,im.tobytes())
def smooth(t):
 t=max(0,min(1,t));return t*t*(3-2*t)
def height(x,z):
 edge=max(abs(x),abs(z));ridge=smooth((edge-11.5)/7.5)
 hills=8.8+2.0*math.sin(x*.37+z*.19)+1.6*math.cos(z*.32-x*.14)
 undulation=(.12*math.sin(x*.55)+.10*math.cos(z*.44))*smooth((edge-9)/5)
 lake_radius=math.sqrt((x/8.)**2+(z/6.6)**2)
 bed=-2.8*(1-smooth((lake_radius-.68)/.32))
 return -.14+ridge*hills+undulation+bed

def terrain():
 n=76;half=19.;step=2*half/n;meshes={k:Geometry() for k in ('terrain_grass','terrain_sand','terrain_mountain')}
 # Add unique triangle vertices: each cell selects one material without texture blending.
 for j in range(n):
  for i in range(n):
   x=-half+i*step;z=-half+j*step;mx=x+step*.5;mz=z+step*.5
   lake=math.sqrt((mx/8.2)**2+(mz/6.8)**2);edge=max(abs(mx),abs(mz))
   key='terrain_sand' if lake<1.28 else ('terrain_mountain' if edge>16.2 else 'terrain_grass');g=meshes[key];start=len(g.pos)
   for xx,zz in ((x,z),(x,z+step),(x+step,z),(x+step,z+step)):
    eps=.02;dx=(height(xx+eps,zz)-height(xx-eps,zz))/(2*eps);dz=(height(xx,zz+eps)-height(xx,zz-eps))/(2*eps);nrm=np.array([-dx,1,-dz]);nrm/=np.linalg.norm(nrm)
    g.pos.append((xx,height(xx,zz),zz));g.norm.append(tuple(nrm));g.uv.append((xx/3,zz/3))
   g.idx.extend((start,start+1,start+2,start+2,start+1,start+3))
 return meshes

def lake():
 g=Geometry();g.pos=[(0,-.02,0)];g.norm=[(0,1,0)];g.uv=[(.5,.5)];n=48
 # Winding is chosen for y-up faces.
 for i in range(n):
  a=math.tau*i/n;g.pos.append((8.0*math.cos(a),-.02,6.6*math.sin(a)));g.norm.append((0,1,0));g.uv.append((.5+.5*math.cos(a),.5+.5*math.sin(a)))
 for i in range(n):g.idx.extend((0,1+(i+1)%n,1+i))
 return g

def ruins():
 g=Geometry();trim=Geometry()
 # Three understated broken gates, placed among trees instead of a central monument.
 for cx,cz,scale in [(-11.,-6.,1.0),(10.,-8.5,.85),(12.,8.,.70)]:
  y=height(cx,cz);spring=2.15*scale;inn=.85*scale;out=1.18*scale
  for sign in (-1,1):
   x=cx+sign*1.02*scale;g.box(x-.16*scale,x+.16*scale,y,y+spring,cz-.25,cz+.25,.025)
  for i in range(11):
   if (cx<0 and i in (0,1)) or (cx>0 and i in (8,9,10)):continue
   a=i*math.pi/11+.006;b=(i+1)*math.pi/11-.006
   trim.prism([(cx+r*math.cos(t),y+spring+r*math.sin(t)) for r,t in ((inn,a),(out,a),(out,b),(inn,b))],2,cz-.25,cz+.25)
  for i in range(3):
   xx=cx-1.65+i*.46;g.box(xx,xx+.39,y,y+.32,cz-.3,cz+.3,.04)
 return g,trim

def main():
 land=terrain();g,trim=ruins();water=lake()
 stone=clean(Image.open(ROOT/'assets/research/m8c-r3/sandstone/abstract.png'),'RGB')
 grass=clean(Image.open(ROOT/'assets/demo/m8a/ground.png'),'RGB')
 # Shift existing green-earth albedo toward leafy jungle while retaining low-frequency structure.
 a=np.asarray(grass,dtype=np.float32);a[:,:,0]*=.72;a[:,:,1]*=1.08;a[:,:,2]*=.69;grass=Image.fromarray(np.uint8(np.clip(a,0,255)))
 rock=clean(Image.open(ROOT/'assets/art-source/m8c-r3/anime-mountain.png'),'RGB').resize((1024,1024),Image.Resampling.LANCZOS)
 waterimg=clean(Image.open(ROOT/'assets/art-source/m8c-r3/anime-water-gimp.png'),'RGB').resize((1024,1024),Image.Resampling.LANCZOS)
 mats={'grass':(grass,False),'sand':(stone,False),'mountain':(rock,False),'ruin':(stone,False),'water':(waterimg,False)}
 meshes={'terrain_grass':(land['terrain_grass'],'grass'),'terrain_sand':(land['terrain_sand'],'sand'),'terrain_mountain':(land['terrain_mountain'],'mountain'),'ruins':(g,'ruin'),'ruin_trim':(trim,'ruin'),'m8b_water_surface':(water,'water')}
 local=write_glb(meshes,[(k,k,(0,0,0)) for k in meshes],mats)
 tree=(ROOT/'assets/demo/m7b-foliage-v6/v6-tree.glb').read_bytes();plant=(ROOT/'assets/art-source/m8c-r3/anime-broadleaf-plant.glb').read_bytes();doc,raw=unpack(merge(local,tree,plant))
 tree_nodes=[copy.deepcopy(n) for n in doc['nodes'] if n['name'] in ('trunk','leaf0','leaf1','leaf2','leaf3')]
 assert len(tree_nodes)==5
 # Keep the originals as the first tree and place all five parts together.
 locations=[(-11,-10),(-12,-2),(-12,5),(-12,11),(-7,-12),(-1,-13),(5,-12),(11,-10),(12,-3),(12,4),(11,10),(-6,12),(6,12),(-15,-14),(-15,-5),(-15,8),(0,-16),(8,-15),(15,-12),(15,1),(15,12),(-8,-8.7),(-5,-9.0),(-2.5,-9.2),(2,-9.5),(5,-8.9),(8,-9.2)]
 original=[n for n in doc['nodes'] if n['name'] in ('trunk','leaf0','leaf1','leaf2','leaf3')]
 for index,(x,z) in enumerate(locations):
  scale=(.8,.95,1.08)[index%3];y=height(x,z)
  nodes=original if index==0 else [copy.deepcopy(n) for n in tree_nodes]
  for n in nodes:
   n['name']=f'jungle-tree-{index}-'+n['name'];n['translation']=[x,y,z];n['scale']=[scale,scale,scale]
   if index:doc['scenes'][0]['nodes'].append(len(doc['nodes']));doc['nodes'].append(n)
 # The Blender-authored leaf geometry is instanced in the foreground and forest understory.
 plant_names=('anime_curved_leaves','anime_leaf_stems')
 plant_nodes=[copy.deepcopy(n) for n in doc['nodes'] if n.get('name') in plant_names]
 originals=[n for n in doc['nodes'] if n.get('name') in plant_names]
 assert len(plant_nodes)==len(originals)==2
 plant_places=[(-2.5,9.8),(2.5,9.8),(-8.8,7.9),(8.9,8.1),(-10.4,2.0),(10.8,1.0),(-10.3,-4.3),(10.2,-5.7),(-7.4,-10.3),(-3,-10.7),(3,-10.5),(7,-10.2),(-14,4),(14,5),(-13,-9),(13,-10)]
 for index,(x,z) in enumerate(plant_places):
  size=(.8,1.0,1.2)[index%3];nodes=originals if index==0 else [copy.deepcopy(n) for n in plant_nodes]
  for n in nodes:
   n['name']=f'jungle-plant-{index}-'+n['name'];n['translation']=[x,height(x,z),z];n['scale']=[size,size,size]
   if index:doc['scenes'][0]['nodes'].append(len(doc['nodes']));doc['nodes'].append(n)
 result=pack(doc,raw);out=ROOT/'assets/demo/m8c-r3/jungle-lake.glb';out.write_bytes(result)
 print(json.dumps({'sha256':hashlib.sha256(result).hexdigest(),'bounds':'38 m square','trees':len(locations),'authored_plants':len(plant_places),'draws':len(doc['nodes']),'terrain_triangles':sum(len(v.idx)//3 for v in land.values())},indent=2))
if __name__=='__main__':main()
