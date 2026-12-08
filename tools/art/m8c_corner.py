"""Experimental M8C composition. Entirely new small original geometry."""
import math,random
import numpy as np
from PIL import Image,ImageDraw
from mesh_v6 import Geometry

def atlas():
 im=Image.new('RGBA',(512,512),(0,0,0,0));d=ImageDraw.Draw(im)
 # A hand-drawn pointed leaf with a pale central rib and secondary veins.
 outline=[(128,476),(97,449),(63,395),(40,325),(30,240),(40,166),(62,100),(96,45),(128,18),(158,40),(188,90),(211,151),(222,224),(215,299),(193,368),(163,434)]
 d.polygon(outline,fill=(48,112,36,255))
 d.polygon([(128,24),(116,79),(107,145),(108,228),(120,310),(128,472),(143,357),(153,263),(156,173),(149,91)],fill=(112,169,38,255))
 d.line([(128,466),(128,315),(131,205),(128,32)],fill=(191,205,84,255),width=4)
 for y in range(100,410,38):
  for side in (-1,1):
   length=(75 if y<300 else 55);d.line([(129,y+45),(129+side*length,y-16)],fill=(131,186,67,255),width=3)
 # Five broad petals with painted highlights and an unmistakable center.
 cx,cy=385,248
 for i in range(5):
  a=i*math.tau/5-math.pi/2; ux,uy=math.cos(a),math.sin(a);vx,vy=-uy,ux
  pts=[(cx+ux*24,cy+uy*24),(cx+ux*94+vx*39,cy+uy*94+vy*39),(cx+ux*155+vx*23,cy+uy*155+vy*23),(cx+ux*166,cy+uy*166),(cx+ux*155-vx*23,cy+uy*155-vy*23),(cx+ux*94-vx*39,cy+uy*94-vy*39)]
  d.polygon(pts,fill=(141+10*(i%2),62,181+8*(i%2),255))
  d.line([(cx+ux*35,cy+uy*35),(cx+ux*145,cy+uy*145)],fill=(227,159,233,255),width=5)
 d.ellipse((cx-25,cy-25,cx+25,cy+25),fill=(231,189,62,255));d.ellipse((cx-10,cy-10,cx+10,cy+10),fill=(255,226,112,255))
 return im

def add(packed,mats):
 rng=random.Random(20261208)
 # Shift the new hero right and behind the player's starting point.
 for g,_ in packed.values():g.pos=[(p[0]+2.35,p[1],p[2]-3.4) for p in g.pos]
 floor=Geometry();floor.box(-5.7,5.7,-.18,-.06,-9,6,.03)
 # Hand-composed uneven paving; the underlying floor fills every joint.
 for zi in range(12):
  z=-8.9+zi*1.23
  for xi in range(8):
   x=-5.4+xi*1.36+(zi%2)*.30
   floor.box(x,x+1.30,-.06,-.02,z,z+1.17,.045)
 g=Geometry();t=Geometry()
 # Three layered, offset arches with physical wedge stones, not the prior blockout.
 for cx,z,scale in [(-2.9,-7.9,1),(-5.0,-10.8,.78),(-.35,-12.5,.72)]:
  for sign in (-1,1):
   x=cx+sign*scale*1.15;g.box(x-.18*scale,x+.18*scale,-.02,2.35*scale,z-.30,z+.30,.035)
   t.box(x-.24*scale,x+.24*scale,2.25*scale,2.42*scale,z-.33,z+.33,.025)
  for i in range(11):
   a=i*math.pi/11+.009;b=(i+1)*math.pi/11-.009
   poly=[(cx+scale*ri*math.cos(k),scale*(2.35+ri*math.sin(k))) for ri,k in ((.98,a),(1.32,a),(1.32,b),(.98,b))]
   t.prism(poly,2,z-.30,z+.30)
 # Short stair and surrounding stone edging.
 for i in range(4):g.box(-1.2,1.0,-.02,.13*(i+1),-7.0+i*.45,-6.57+i*.45,.025)
 for x in (-5.45,5.45):g.box(x-.12,x+.12,-.06,.48,-8.8,5.5,.04)
 packed['floor_m8c']=(floor,'stone');packed['corner_masonry']=(g,'stone');packed['corner_moulding']=(t,'trim')
 # Validated upward, coplanar water surface; no vertical surface uses this shader.
 water=Geometry();water.pos=[(-5.0,.015,-7.2),(-5.0,.015,-2.5),(-2.7,.015,-2.5),(-2.7,.015,-7.2)]
 water.norm=[(0,1,0)]*4;water.uv=[(0,0),(0,1),(1,1),(1,0)];water.idx=[0,1,2,0,2,3]
 mats['water']=(Image.new('RGB',(8,8),(31,171,177)),False);packed['m8b_water_surface']=(water,'water')
 leaves=Geometry();flowers=Geometry();mats['painted_foliage']=(atlas(),True)
 def card(geo,center,scale,angle,uv):
  cx,cy,cz=center;right=np.array([math.cos(angle),0,math.sin(angle)])*scale*.48;up=np.array([.15*math.sin(angle),1,-.15*math.cos(angle)])*scale*.5;c=np.array([cx,cy,cz]);points=[c-right-up,c+right-up,c+right+up,c-right+up]
  n=np.cross(points[1]-points[0],points[2]-points[0]);n/=np.linalg.norm(n);i=len(geo.pos)
  geo.pos.extend(map(tuple,points));geo.norm.extend([tuple(n)]*4);u0,u1=uv;geo.uv.extend([(u0,1),(u1,1),(u1,0),(u0,0)]);geo.idx.extend((i,i+1,i+2,i,i+2,i+3))
 for cx,cz in [(-4.4,2.8),(-4.6,.2),(-3.8,-1.8),(-2.6,2.7),(-1.4,-4.8),(4.6,.8),(4.5,3.2),(3.7,-2.8)]:
  for j in range(8):
   angle=rng.uniform(0,math.tau);distance=rng.uniform(.05,.55);size=rng.uniform(.7,1.15)
   card(leaves,(cx+math.cos(angle)*distance,.35+size*.25,cz+math.sin(angle)*distance),size,angle,(0,.5))
  for j in range(3):
   angle=rng.uniform(0,math.tau);card(flowers,(cx+rng.uniform(-.4,.4),rng.uniform(.4,.8),cz+rng.uniform(-.35,.35)),.36,angle,(.5,1))
 packed['foliage_cards']=(leaves,'painted_foliage');packed['flower_cards']=(flowers,'painted_foliage')
 return packed,mats
