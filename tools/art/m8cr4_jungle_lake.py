#!/usr/bin/env python3
"""Deterministic 38 m jungle-lake scene using original geometry and credited local assets."""
import copy,hashlib,json,math,random,sys
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tasks/m8c_art_code'));sys.path.insert(0,str(ROOT/'tools/assets'))
from mesh_v6 import Geometry,write_glb,sweep
from generate_m8a_terrain import merge,unpack,pack
rng=random.Random(12039)
def clean(im,mode):
 im=im.convert(mode);return Image.frombytes(mode,im.size,im.tobytes())
def smooth(t):
 t=max(0,min(1,t));return t*t*(3-2*t)
from lake_profile import height, radius, mesh_height
from m8cr4_planting import layout

def terrain():
 n=76;half=19.;step=2*half/n;meshes={k:Geometry() for k in ('terrain_grass','terrain_sand','terrain_mountain')}
 # Add unique triangle vertices: each cell selects one material without texture blending.
 for j in range(n):
  for i in range(n):
   x=-half+i*step;z=-half+j*step;mx=x+step*.5;mz=z+step*.5
   lake=radius(mx,mz);edge=max(abs(mx),abs(mz))
   key='terrain_sand' if lake<1.16 else ('terrain_mountain' if edge>16.2 else 'terrain_grass');g=meshes[key];start=len(g.pos)
   for xx,zz in ((x,z),(x,z+step),(x+step,z),(x+step,z+step)):
    eps=.02;dx=(height(xx+eps,zz)-height(xx-eps,zz))/(2*eps);dz=(height(xx,zz+eps)-height(xx,zz-eps))/(2*eps);nrm=np.array([-dx,1,-dz]);nrm/=np.linalg.norm(nrm)
    g.pos.append((xx,height(xx,zz),zz));g.norm.append(tuple(nrm));g.uv.append((xx/3,zz/3))
   g.idx.extend((start,start+1,start+2,start+2,start+1,start+3))
 return meshes

def lake():
 g=Geometry();g.pos=[(0,-.02,0)];g.norm=[(0,1,0)];g.uv=[(.5,.5)];n=96
 # Winding is chosen for y-up faces.
 for i in range(n):
  a=math.tau*i/n;g.pos.append((8.0*1.15*math.cos(a),-.02,6.6*1.15*math.sin(a)));g.norm.append((0,1,0));g.uv.append((.5+.5*math.cos(a),.5+.5*math.sin(a)))
 for i in range(n):g.idx.extend((0,1+(i+1)%n,1+i))
 return g

def ruins():
 g=Geometry();trim=Geometry()
 # Three understated broken gates, placed among trees instead of a central monument.
 for cx,cz,scale in [(-11.,-6.,1.0),(10.,-8.5,.85),(12.,8.,.70)]:
  y=max(mesh_height(cx+dx,cz+dz) for dx in (-1.3*scale,1.3*scale) for dz in (-.3,.3));spring=2.15*scale;inn=.85*scale;out=1.18*scale
  for sign in (-1,1):
   x=cx+sign*1.02*scale;g.box(x-.16*scale,x+.16*scale,y,y+spring,cz-.25,cz+.25,.025)
  for i in range(11):
   if (cx<0 and i in (0,1)) or (cx>0 and i in (8,9,10)):continue
   a=i*math.pi/11+.006;b=(i+1)*math.pi/11-.006
   trim.prism([(cx+r*math.cos(t),y+spring+r*math.sin(t)) for r,t in ((inn,a),(out,a),(out,b),(inn,b))],2,cz-.25,cz+.25)
  for i in range(3):
   xx=cx-1.65+i*.46;g.box(xx,xx+.39,y,y+.32,cz-.3,cz+.3,.04)
 # A supported focal gate with layered masonry and carved-looking inset bands.
 cx,cz=0.,-10.5;y=max(mesh_height(x,cz+z) for x in (-2.2,2.2) for z in (-.5,.5));spring=2.55;inn=1.15;out=1.48
 for side in (-1,1):
  x=side*1.48
  for k in range(6):
   g.box(x-.22,x+.22,y+k*.43,y+(k+1)*.43-.012,cz-.34,cz+.34,.03)
  g.box(x-.37,x+.37,y,y+.20,cz-.48,cz+.48,.03)
  g.box(x-.37,x+.37,y+2.48,y+2.65,cz-.48,cz+.48,.03)
 for i in range(15):
  a=i*math.pi/15+.004;b=(i+1)*math.pi/15-.004
  trim.prism([(cx+r*math.cos(t),y+spring+r*math.sin(t)) for r,t in ((inn,a),(out,a),(out,b),(inn,b))],2,cz-.36,cz+.36)
 # Thin inset bands add real geometry, with a continuous lintel footing.
 for side in (-1,1):
  x=side*1.48
  trim.box(x-.16,x+.16,y+.37,y+.45,cz+.34,cz+.39,.01)
  trim.box(x-.16,x+.16,y+1.02,y+1.10,cz+.34,cz+.39,.01)
  trim.box(x-.16,x+.16,y+1.69,y+1.77,cz+.34,cz+.39,.01)
 return g,trim

def lakebed():
 rocks=Geometry();plants=Geometry()
 # Boulders intersect the triangulated lakebed, with a visible emerging crown.
 for x,z,w in [(-2.8,1.2,.65),(1.8,-1.8,.85),(3.2,.5,.5),(-1.1,-3.2,.48),(0.3,2.5,.55)]:
  y=mesh_height(x,z);poly=[(x-w,z-w*.5),(x-w*.6,z-w),(x+w*.55,z-w*.8),(x+w,z),(x+w*.5,z+w*.7),(x-w*.5,z+w*.6)]
  rocks.prism(poly,1,y-.16,y+w*.55)
 # Narrow three-dimensional aquatic blades, visible from both sides.
 for x,z in [(-1.4,.7),(-1.8,-.2),(1.1,-.5),(2.4,1.7),(-3,-1.6),(.3,-2.7),(3.2,-1.6)]:
  y=mesh_height(x,z)
  for j in range(7):
   a=j*math.tau/7;w=.055;h=.45+.08*(j%3);dx,dz=math.cos(a),math.sin(a);px,pz=-dz*w,dx*w
   v=[(x+px,y,z+pz),(x-px,y,z-pz),(x+dx*.28,y+h,z+dz*.28)];start=len(plants.pos)
   for vx,vy,vz in v:plants.pos.append((vx,vy,vz));plants.norm.append((0,1,0));plants.uv.append((vx*.2,vz*.2))
   plants.idx.extend((start,start+1,start+2,start+2,start+1,start))
 return rocks,plants

def palm_tree():
 """Small stylized palm: tapered bent trunk plus individually shaped 3-D leaflets."""
 trunk=Geometry();leaves=Geometry()
 sweep(trunk,[(0,0,0),(.05,1,0),(.12,2,.06),(.23,3,.09),(.35,3.8,.12)],[.20,.17,.13,.10,.075],sides=7)
 for k in range(11):
  angle=k*math.tau/11+.16;direction=np.array([math.cos(angle),0,math.sin(angle)]);side=np.array([-math.sin(angle),0,math.cos(angle)]);origin=np.array([.35,3.8,.12])
  def center(t):return origin+direction*(2.1*t)+np.array([0,.35*math.sin(math.pi*t)-.85*t*t,0])
  samples=[center(j/7) for j in range(8)]
  sweep(trunk,samples,[.045*(1-j/8) for j in range(8)],sides=5)
  for j in range(1,7):
   t=j/7;c=center(t);length=.45*(1-t)+.10
   for sign in (-1,1):
    tip=c+side*(sign*length)+direction*.20+np.array([0,-.10-.10*t,0]);base0=c-direction*.105;base1=c+direction*.105
    normal=np.cross(base1-base0,tip-base0);normal/=np.linalg.norm(normal);start=len(leaves.pos)
    for v,uv in ((base0,(0,.2)),(base1,(0,.8)),(tip,(1,.5))):leaves.pos.append(tuple(v));leaves.norm.append(tuple(normal));leaves.uv.append(uv)
    leaves.idx.extend((start,start+1,start+2))
 return trunk,leaves

def painted_leaf_palette():
 im=Image.new('RGBA',(128,64),(45,120,51,255));d=ImageDraw.Draw(im);r=random.Random(8481)
 for i in range(180):
  x=r.randrange(128);y=r.randrange(64);c=r.choice([(91,157,49,255),(111,171,48,255),(61,137,55,255),(38,101,48,255)])
  d.line((x,y,x+r.randrange(2,12),y-r.randrange(0,3)),fill=c,width=r.choice((1,2,3)))
 return im

def main():
 land=terrain();g,trim=ruins();water=lake();rocks,aquatic=lakebed();palm_trunk,palm_leaves=palm_tree()
 stone=clean(Image.open(ROOT/'assets/research/m8c-r3/sandstone/abstract.png'),'RGB')
 grass=clean(Image.open(ROOT/'assets/demo/m8a/ground.png'),'RGB')
 # Shift existing green-earth albedo toward leafy jungle while retaining low-frequency structure.
 a=np.asarray(grass,dtype=np.float32);a[:,:,0]*=.72;a[:,:,1]*=1.08;a[:,:,2]*=.69;grass=Image.fromarray(np.uint8(np.clip(a,0,255)))
 rock=clean(Image.open(ROOT/'assets/art-source/m8c-r3/anime-mountain.png'),'RGB').resize((1024,1024),Image.Resampling.LANCZOS)
 waterimg=clean(Image.open(ROOT/'assets/art-source/m8c-r3/anime-water-gimp.png'),'RGB').resize((1024,1024),Image.Resampling.LANCZOS)
 mats={'grass':(grass,False),'sand':(stone,False),'mountain':(rock,False),'ruin':(stone,False),'water':(waterimg,False),'aquatic':(Image.new('RGB',(4,4),(45,133,68)),False),'palm_bark':(clean(Image.open(ROOT/'assets/research/m8c-r3/wood/ramp.png'),'RGB'),False),'palm_leaves':(painted_leaf_palette(),True)}
 meshes={'terrain_grass':(land['terrain_grass'],'grass'),'terrain_sand':(land['terrain_sand'],'sand'),'terrain_mountain':(land['terrain_mountain'],'mountain'),'ruins':(g,'ruin'),'ruin_trim':(trim,'ruin'),'m8b_water_surface':(water,'water'),'lakebed_rocks':(rocks,'ruin'),'aquatic_plants':(aquatic,'aquatic'),'jungle_palm_trunk':(palm_trunk,'palm_bark'),'jungle_palm_fronds':(palm_leaves,'palm_leaves')}
 local=write_glb(meshes,[(k,k,(0,0,0)) for k in meshes],mats)
 tree=(ROOT/'assets/demo/m7b-foliage-v6/v6-tree.glb').read_bytes();plant=(ROOT/'assets/art-source/m8c-r3/anime-broadleaf-plant.glb').read_bytes();vine=(ROOT/'assets/demo/m7b-foliage-v5/vine.glb').read_bytes();doc,raw=unpack(merge(local,tree,plant,vine))
 tree_nodes=[copy.deepcopy(n) for n in doc['nodes'] if n['name'] in ('trunk','leaf0','leaf1','leaf2','leaf3')]
 assert len(tree_nodes)==5
 # Keep the originals as the first tree and place all five parts together.
 planting=layout();locations=planting['trees']
 for index,q in enumerate(locations):q['collision_radius']*=max(1.,(.78,1.05,1.28)[index%3])
 # The same generated tree positions and radii feed runtime collision.
 hdr=ROOT/'src/platform/mobile/jungle_r4_placements.hpp'
 hdr.write_text('#pragma once\n#include <array>\nnamespace painter::explore {\ninline constexpr std::array<std::array<float,3>,27> jungleR4Trees{{\n'+''.join('    std::array<float,3>{%.7ff,%.7ff,%.7ff},\n'%(q['x'],q['z'],q['collision_radius']) for q in locations)+'}};\n}\n')
 (ROOT/'assets/demo/m8c-r4/planting.json').write_text(json.dumps(planting,indent=2)+'\n')
 original=[n for n in doc['nodes'] if n['name'] in ('trunk','leaf0','leaf1','leaf2','leaf3')]
 palms=[n for n in doc['nodes'] if n.get('name') in ('jungle_palm_trunk','jungle_palm_fronds')]
 palm_templates=[copy.deepcopy(n) for n in palms];assert len(palms)==2
 palm_used=False
 for index,q in enumerate(locations):
  x,z=q['x'],q['z'];scale=q['scale'];y=mesh_height(x,z)
  angle=q['yaw'];ratio=(.78,1.05,1.28)[index%3];palm=index%5==4
  if palm:
   nodes=palms if not palm_used else [copy.deepcopy(n) for n in palm_templates];is_copy=palm_used;palm_used=True
  else:
   nodes=original if index==0 else [copy.deepcopy(n) for n in tree_nodes];is_copy=index!=0
  for n in nodes:
   n['name']=f'jungle-tree-{index}-'+n['name'];n['translation']=[x,y,z];n['scale']=[scale*ratio,scale*(1.2 if index%3==0 else .88 if index%3==2 else 1.),scale*ratio];n['rotation']=[0,math.sin(angle/2),0,math.cos(angle/2)]
   if is_copy:doc['scenes'][0]['nodes'].append(len(doc['nodes']));doc['nodes'].append(n)
 # The Blender-authored leaf geometry is instanced in the foreground and forest understory.
 plant_names=('anime_curved_leaves','anime_leaf_stems')
 plant_nodes=[copy.deepcopy(n) for n in doc['nodes'] if n.get('name') in plant_names]
 originals=[n for n in doc['nodes'] if n.get('name') in plant_names]
 assert len(plant_nodes)==len(originals)==2
 plant_places=planting['understory']
 for index,q in enumerate(plant_places):
  x,z=q['x'],q['z'];size=q['scale'];angle=q['yaw'];nodes=originals if index==0 else [copy.deepcopy(n) for n in plant_nodes]
  for n in nodes:
   n['name']=f'jungle-plant-{index}-'+n['name'];n['translation']=[x,mesh_height(x,z),z];n['scale']=[size,size,size];n['rotation']=[0,math.sin(angle/2),0,math.cos(angle/2)]
   if index:doc['scenes'][0]['nodes'].append(len(doc['nodes']));doc['nodes'].append(n)
 # Reuse the earlier authored branching vine as a foreground relief on the focal arch.
 vine_nodes=[n for n in doc['nodes'] if n.get('name') in ('vine_stem','vine0','vine1','vine2','vine3')]
 assert len(vine_nodes)==5
 gate_y=max(mesh_height(x,-10.5+z) for x in (-2.2,2.2) for z in (-.5,.5))
 for node in vine_nodes:node['name']='focal-ruin-'+node['name'];node['translation']=[0,gate_y,-10.5]
 result=pack(doc,raw);out=ROOT/'assets/demo/m8c-r4/jungle-lake-r4.glb';out.parent.mkdir(parents=True,exist_ok=True);out.write_bytes(result)
 print(json.dumps({'sha256':hashlib.sha256(result).hexdigest(),'bounds':'38 m square','trees':len(locations),'authored_plants':len(plant_places),'draws':len(doc['nodes']),'terrain_triangles':sum(len(v.idx)//3 for v in land.values())},indent=2))
if __name__=='__main__':main()
