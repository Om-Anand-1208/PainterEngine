#!/usr/bin/env python3
"""Original M8C focal monument study; deterministic restricted-glTF export.

No reference pixels are used. Texture input is a separately recorded CC0
research photograph; see assets/research/m8c-polyhaven/PROVENANCE.md.
"""
import argparse, hashlib, json, math, random, sys
from pathlib import Path
from PIL import Image, ImageEnhance, ImageOps, ImageChops
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tasks/m8c_art_code'))
from mesh_v6 import Geometry, write_glb

def build(output,seed=633,detail=1,iteration=1,corner=False):
 rng=random.Random(seed)
 source=ROOT/'assets/research/m8c-polyhaven/sandstone_cracks_diff_1k.jpg'
 im=Image.open(source).convert('RGB').resize((1024,1024),Image.Resampling.LANCZOS)
 # Keep the mineral structure; pull the photographic input toward warm sandstone.
 grey=ImageOps.grayscale(im); grey=ImageEnhance.Contrast(grey).enhance(.68)
 warm=ImageOps.colorize(grey,black='#765b48',white='#f0d9ac')
 stone=Image.blend(warm,Image.new('RGB',warm.size,(210,178,135)),.24)
 trim=ImageEnhance.Brightness(stone).enhance(1.10)
 shadow=ImageEnhance.Brightness(stone).enhance(.61 if iteration==1 else .90)
 meshes={k:Geometry() for k in ('masonry','trim','recess')}
 g,t,d=(meshes[k] for k in ('masonry','trim','recess'))
 # A solid inset back prevents holes between irregular front courses.
 d.box(-2.36,2.36,.08,4.25,-.54,-.25,.03)
 for row in range(9):
  y0=.12+row*.44; y1=y0+.43; x=-2.34-(.28 if row%2 else 0)
  while x<2.34:
   width=rng.uniform(.50,.78); a=max(-2.34,x+.008);b=min(2.34,x+width-.008)
   if b-a>.08: g.box(a,b,y0,y1,-.38,rng.uniform(-.12,-.09),.025)
   x+=width
 # Recessed face and slender layered architectural frame.
 d.box(-1.29,1.29,.55,3.08,-.10,.025,.015)
 for x in (-1.44,1.44):
  g.box(x-.14,x+.14,.16,3.23,-.14,.16,.025)
  t.box(x-.18,x+.18,.18,.34,-.10,.23,.026)
  t.box(x-.18,x+.18,2.98,3.15,-.10,.23,.026)
  t.box(x-.07,x+.07,.38,2.94,.13,.21,.012)
 for y in (.40,3.14):
  t.box(-1.64,1.64,y,y+.105,-.12,.23,.015)
 for x in (-1.18,1.18):t.box(x-.035,x+.035,.58,3.03,.025,.13,.008)
 for y in (.57,2.97):t.box(-1.20,1.20,y,y+.055,.025,.13,.008)
 # Sun-wheel raised rings, rays, and boss are real silhouette geometry.
 cx,cy=0,2.12
 def sector(ri,ro,a,b,z0,z1,target=t):
  target.prism([(cx+ri*math.cos(a),cy+ri*math.sin(a)),(cx+ro*math.cos(a),cy+ro*math.sin(a)),(cx+ro*math.cos(b),cy+ro*math.sin(b)),(cx+ri*math.cos(b),cy+ri*math.sin(b))],2,z0,z1)
 for i in range(48):
  a=i*math.tau/48;b=(i+1)*math.tau/48
  for ri,ro in ((.82,.87),(.73,.77),(.24,.28)):
   sector(ri,ro,a,b,.025,.145 if iteration==1 else .095)
 for i in range(16):
  a=i*math.tau/16
  da=.048 if i%2==0 else .035
  t.prism([(cx+.26*math.cos(a-da*1.6),cy+.26*math.sin(a-da*1.6)),(cx+.71*math.cos(a),cy+.71*math.sin(a)),(cx+.26*math.cos(a+da*1.6),cy+.26*math.sin(a+da*1.6))],2,.035,.17 if iteration==1 else .105)
 for i in range(16):sector(.12,.21,i*math.tau/16,(i+1)*math.tau/16,.04,.205 if iteration==1 else .12)
 # Raised blocks and triangular cap around the wheel add deep, readable shadow.
 for side in (-1,1):
  for row in range(5):
   y=.75+row*.41;x=side*.99
   t.prism([(x-.08,y),(x,y+.08),(x+.08,y),(x,y-.08)],2,.035,.125)
 for i in range(11):
  x=-1.16+i*.22
  t.prism([(x, .72),(x+.09,.80),(x+.18,.72),(x+.09,.64)],2,.035,.13)
 # Wedge-block ornamental arch and projecting stepped cornice.
 for layer,(ri,ro,z0,z1) in enumerate(((1.54,1.74,-.08,.12),(1.78,1.98,-.11,.19))):
  for i in range(13):
   a=i*math.pi/13+.004;b=(i+1)*math.pi/13-.004
   points=[(ri*math.cos(a),2.98+ri*math.sin(a)*.62),(ro*math.cos(a),2.98+ro*math.sin(a)*.62),(ro*math.cos(b),2.98+ro*math.sin(b)*.62),(ri*math.cos(b),2.98+ri*math.sin(b)*.62)]
   t.prism(points,2,z0,z1)
 for y,z in ((4.19,.18),(4.27,.28),(4.35,.36)):
  t.box(-2.48,2.48,y,y+.10,-.38,z,.025)
 for i in range(16):
  x=-2.25+i*.30;t.box(x,x+.17,4.08,4.18,-.10,.23,.014)
 for y,z in ((.00,.38),(.10,.31),(.20,.24)):
  g.box(-2.48,2.48,y,y+.09,-.56,z,.035)
 # A clipped, stepped outline rather than one featureless rectangle.
 if detail:
  for side in (-1,1):
   x=side*2.16
   for row in range(4):
    y=.6+row*.8;t.box(x-.12,x+.12,y,y+.36,-.08,.15,.035)
 if iteration>=4:
  # Individual shallow-cut ornaments keep the silhouette and facets physical.
  for side in (-1,1):
   x=side*1.45
   for row in range(15):
    y=.43+row*.165
    t.prism([(x-.052,y),(x,y+.052),(x+.052,y),(x,y-.052)],2,.208,.235)
    if row%2==0:
     t.prism([(x-.025,y),(x,y+.025),(x+.025,y),(x,y-.025)],2,.235,.249)
  for i in range(24):
   a=i*math.tau/24
   ri,ro=.775,.814
   da=.017
   sector(ri,ro,a-da,a+da,.04,.10)
  for i in range(23):
   x=-1.56+i*.14
   t.prism([(x,3.18),(x+.045,3.225),(x+.09,3.18),(x+.045,3.135)],2,.23,.252)
 mats={'stone':(stone,False),'trim':(trim,False),'shadow':(shadow,False)}
 packed={'masonry':(g,'stone'),'trim':(t,'trim'),'recess':(d,'shadow')}
 if iteration==3:
  # Direction-independent AO baked in Blender; rings remain real geometry.
  ao=Image.open(ROOT/'assets/art-source/m8c/panel-ao.png').convert('L').resize(stone.size,Image.Resampling.LANCZOS)
  factor=Image.blend(Image.new('L',ao.size,255),ao,.20)
  panel=ImageChops.multiply(stone,Image.merge('RGB',(factor,factor,factor)))
  mats['panel']=(panel,False);q=Geometry()
  q.pos=[(-1.1,1.02,.027),(1.1,1.02,.027),(1.1,3.22,.027),(-1.1,3.22,.027)]
  q.norm=[(0.,0.,1.)]*4;q.uv=[(0,1),(1,1),(1,0),(0,0)];q.idx=[0,1,2,0,2,3]
  packed['ao_panel']=(q,'panel')
 if corner:
  from m8c_corner import add
  packed,mats=add(packed,mats)
 data=write_glb(packed,[(k,k,(0,0,0)) for k in packed],mats)
 output.parent.mkdir(parents=True,exist_ok=True);output.write_bytes(data)
 print(json.dumps({'path':str(output),'sha256':hashlib.sha256(data).hexdigest(),'triangles':sum(len(v[0].idx)//3 for v in packed.values()),'draws':len(packed),'height_m':4.45,'source_sha256':hashlib.sha256(source.read_bytes()).hexdigest()},indent=2))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);p.add_argument('--detail',type=int,default=1,choices=(0,1));p.add_argument('--iteration',type=int,default=1,choices=(1,2,3,4));p.add_argument('--corner',action='store_true');a=p.parse_args();build(a.output,detail=a.detail,iteration=a.iteration,corner=a.corner)
