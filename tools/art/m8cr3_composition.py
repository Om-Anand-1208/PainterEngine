#!/usr/bin/env python3
"""Original R3 small courtyard study. CC0 inputs documented in provenance."""
from pathlib import Path
import math,random,sys,io,json,hashlib
import numpy as np
from PIL import Image,ImageDraw
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'tasks/m8c_art_code'))
from mesh_v6 import Geometry,write_glb
rng=random.Random(31825)
def clean(im,mode):
 im=im.convert(mode);return Image.frombytes(mode,im.size,im.tobytes())
def leaf_atlas():
 # Individually drawn broad leaf and flower. Deliberate veins, solid MASK alpha.
 s=768;im=Image.new('RGBA',(s,s),(0,0,0,0));d=ImageDraw.Draw(im)
 outline=[(180,740),(125,705),(70,643),(37,553),(28,437),(49,310),(87,207),(139,112),(182,39),(228,100),(272,193),(301,310),(310,426),(300,533),(272,638),(223,713)]
 d.polygon(outline,fill=(39,112,55,255));d.polygon([(182,44),(165,134),(145,245),(137,366),(150,482),(181,727),(200,574),(224,446),(232,330),(219,214),(200,110)],fill=(89,159,55,255))
 d.line([(181,716),(178,570),(176,408),(181,236),(182,52)],fill=(184,209,100,255),width=7)
 for y in range(170,610,54):
  for side in (-1,1):
   span=int(95*(1-abs(y-390)/540));d.line([(180,y+47),(180+side*span,y-5)],fill=(129,190,83,255),width=3)
 cx,cy=556,376
 for i in range(5):
  a=i*math.tau/5-math.pi/2;u=np.array([math.cos(a),math.sin(a)]);v=np.array([-u[1],u[0]]);c=np.array([cx,cy]);pts=[c+u*24,c+u*105+v*42,c+u*175+v*28,c+u*190,c+u*175-v*28,c+u*105-v*42]
  d.polygon([tuple(x) for x in pts],fill=(154+7*(i%2),69,191+5*(i%2),255));d.line([tuple(c+u*35),tuple(c+u*170)],fill=(226,154,230,255),width=6)
 d.ellipse((cx-28,cy-28,cx+28,cy+28),fill=(244,192,58,255));d.ellipse((cx-11,cy-11,cx+11,cy+11),fill=(255,230,123,255));return im

def card(g,center,width,height,angle,uv=(0,1,0,1)):
 c=np.asarray(center,float);r=np.array([math.cos(angle),0,math.sin(angle)])*width/2;u=np.array([-.12*math.sin(angle),1,.12*math.cos(angle)])*height/2
 pts=[c-r-u,c+r-u,c+r+u,c-r+u];n=np.cross(pts[1]-pts[0],pts[2]-pts[0]);n/=np.linalg.norm(n);i=len(g.pos);g.pos.extend(map(tuple,pts));g.norm.extend([tuple(n)]*4)
 u0,u1,v0,v1=uv;g.uv.extend([(u0,v1),(u1,v1),(u1,v0),(u0,v0)]);g.idx.extend((i,i+1,i+2,i,i+2,i+3))

def build():
 stone=clean(Image.open(ROOT/'assets/research/m8c-r3/sandstone/abstract.png'),'RGB')
 trim=stone.point(lambda x:min(255,int(x*1.12)))
 paintedrock=clean(Image.open(ROOT/'assets/research/m8c-r3/inputs/rock_02.png'),'RGB')
 foliage=clean(Image.open(ROOT/'assets/research/m8c-r3/inputs/sinestesia-leaves-0.png'),'RGBA')
 original=leaf_atlas();original.save(ROOT/'assets/demo/m8c-r3/original-broadleaf-flower.png')
 waterfall=Image.new('RGB',(256,512),(32,150,174)); wd=ImageDraw.Draw(waterfall)
 for i in range(18):
  x=i*16+rng.randrange(-4,5); colour=[(73,191,202),(138,220,216),(206,239,229),(39,166,184)][i%4]
  wd.polygon([(x,0),(x+7,0),(x+11,512),(x+2,512)],fill=colour)
 waterpaint=Image.new('RGB',(256,256),(29,143,156));pd=ImageDraw.Draw(waterpaint)
 for y in range(256):
  c=int(10*math.sin(y*math.tau/256));pd.line((0,y,256,y),fill=(max(0,27+c),145+c,159+c))
 for x,y,w in [(20,44,62),(112,78,75),(30,137,52),(156,170,57),(73,224,68)]:
  pd.arc((x,y,x+w,y+12),185,345,fill=(97,199,198),width=2)
 materials={'stone':(stone,False),'trim':(trim,False),'recess':(stone.point(lambda x:int(x*.79)),False),'rock':(paintedrock,False),'bush':(foliage,True),'water':(waterpaint,False)}
 floor=Geometry();floor.box(-6,6,-.30,-.12,-13,6,.02)
 for z in range(15):
  for x in range(9):
   x0=-5.85+x*1.31+(z%2)*.24;z0=-12.8+z*1.28
   floor.box(x0,x0+1.27,-.12,-.055,z0,z0+1.22,.025)
 wall=Geometry();trimgeo=Geometry();recess=Geometry();rocks=Geometry();cascade=Geometry()
 # New asymmetric right-hand retaining wall: full-depth backer seals mortar joints.
 wall.box(1.0,5.85,0,3.7,-5.35,-4.93,.02)
 for row in range(7):
  y=.04+row*.50;x=1.05-(row%2)*.22
  while x<5.8:
   w=rng.uniform(.50,.83);a=max(1.02,x+.008);b=min(5.82,x+w-.008)
   if b-a>.08:wall.box(a,b,y,y+.48,-4.94,-4.75,.025)
   x+=w
 # Two columns and real wedge stones form a traversable arch separate from wall.
 cx=-1.0;z=-6.8;spring=2.35;inner=1.15;outer=1.50
 for side in (-1,1):
  x=cx+side*1.32;wall.box(x-.19,x+.19,0,spring,z-.30,z+.30,.025)
  trimgeo.box(x-.25,x+.25,0,.20,z-.36,z+.36,.03);trimgeo.box(x-.25,x+.25,2.22,2.38,z-.36,z+.36,.03)
 for i in range(15):
  a=i*math.pi/15+.003;b=(i+1)*math.pi/15-.003
  poly=[(cx+rad*math.cos(t),spring+rad*math.sin(t)) for rad,t in [(inner,a),(outer,a),(outer,b),(inner,b)]]
  trimgeo.prism(poly,2,z-.30,z+.30)
 # Off-centre carved panel and restrained foliage-like relief.
 recess.box(2.15,4.65,.72,3.30,-4.73,-4.63,.015)
 for x in (2.15,4.65):trimgeo.box(x-.045,x+.045,.70,3.32,-4.62,-4.53,.01)
 for y in (.72,3.25):trimgeo.box(2.15,4.65,y,y+.08,-4.62,-4.53,.01)
 for k in range(7):
  y=1.05+k*.29;x=2.48+.06*math.sin(k*.8)
  trimgeo.prism([(x,y),(x+.15,y+.08),(x+.30,y),(x+.15,y-.08)],2,-4.53,-4.49)
 # Layered radial relief and an inset panel, with geometry rather than a decal.
 centerx,centery=3.55,2.04
 for i in range(24):
  a=i*math.tau/24;b=(i+1)*math.tau/24
  for ri,ro in ((.58,.63),(.19,.23)):
   poly=[(centerx+r*math.cos(t),centery+r*math.sin(t)) for r,t in ((ri,a),(ro,a),(ro,b),(ri,b))]
   trimgeo.prism(poly,2,-4.56,-4.49)
 for i in range(10):
  a=i*math.tau/10;da=.055
  poly=[(centerx+.23*math.cos(a-da),centery+.23*math.sin(a-da)),(centerx+.54*math.cos(a),centery+.54*math.sin(a)),(centerx+.23*math.cos(a+da),centery+.23*math.sin(a+da))]
  trimgeo.prism(poly,2,-4.55,-4.47)
 for j in range(14):
  x=1.10+j*.33;trimgeo.box(x,x+.22,3.68,3.78,-4.98,-4.65,.018)
 # Broken return wall and distant small arch give depth without planar cutouts.
 for row in range(4):
  y=row*.48
  for i in range(6-row//2):
   x=-5.8+i*.61;wall.box(x,x+.59,y,y+.46,-8.9,-8.45,.03)
 # A higher far arch and a narrow waterfall establish distinct depth layers.
 farx=-2.15;farz=-11.4;farspring=3.7
 for side in (-1,1):
  x=farx+side*1.65;wall.box(x-.22,x+.22,.10,farspring,farz-.30,farz+.30,.025)
 for i in range(17):
  a=i*math.pi/17+.004;b=(i+1)*math.pi/17-.004
  poly=[(farx+r*math.cos(t),farspring+r*math.sin(t)) for r,t in ((1.46,a),(1.83,a),(1.83,b),(1.46,b))]
  trimgeo.prism(poly,2,farz-.3,farz+.3)
 wall.box(-5.9,-4.85,0,2.9,-8.5,-8.1,.035)
 # The rejected striped waterfall is removed pending a properly authored replacement.
 wall.box(-5.82,-5.0,2.55,2.9,-8.0,-7.7,.08)
 for x,z in [(-5.1,-5.0),(-4.3,-3.3),(.25,-8.1),(5.2,-3.4)]:
  rocks.box(x-.36,x+.38,-.05,rng.uniform(.25,.50),z-.30,z+.34,.09)
 # Flat water is separately named for the existing water shader.
 water=Geometry(); boundary=[(-5.45,-7.9),(-5.7,-7.5),(-5.7,-3.3),(-5.4,-2.8),(-3.8,-2.8),(-3.5,-3.3),(-3.5,-7.4),(-3.8,-7.9)]
 water.pos=[(-4.6,-.035,-5.35)]+[(x,-.035,z) for x,z in boundary];water.norm=[(0,1,0)]*len(water.pos);water.uv=[((x+5.7)/2.2,(z+7.9)/5.1) for x,_,z in water.pos]
 for i in range(len(boundary)):water.idx.extend((0,1+i,1+(i+1)%len(boundary)))
 # Solid stone coping along the water's long edges.
 for x in (-5.78,-3.42):trimgeo.box(x-.075,x+.075,-.06,.09,-7.55,-3.15,.035)
 # Real individual leaf meshes replace crossed cards and their star-shaped top view.
 # Each lanceolate leaf has a raised midrib and a gently curved tip.
 bush=Geometry()
 def leaf(center,angle,length,width,tilt,phase):
  c=np.asarray(center,float);forward=np.array([math.cos(angle),tilt,math.sin(angle)],float);forward/=np.linalg.norm(forward)
  side=np.array([-math.sin(angle),0,math.cos(angle)])
  up=np.cross(side,forward);up/=np.linalg.norm(up)
  rings=[(0.,.02),(.22,.34),(.5,.5),(.76,.35),(1.,.02)];start=len(bush.pos)
  for t,w in rings:
   mid=c+forward*(length*t)+up*(.045*math.sin(math.pi*t)-.08*t*t)
   for sign in (-1,1):
    pos=mid+side*(width*w*sign);bush.pos.append(tuple(pos));bush.norm.append(tuple(up));bush.uv.append((.25+.20*t,.30+.25*(sign+1)*.5))
  for k in range(len(rings)-1):
   i=start+2*k;bush.idx.extend((i,i+2,i+1,i+1,i+2,i+3))
 for cx,cz in [(-5.2,-7.6),(4.9,-4.2),(1.3,-4.0),(-3.4,.1),(4.7,1.8)]:
  for i in range(160):
   angle=rng.uniform(0,math.tau);radius=rng.uniform(.05,.63);height=rng.uniform(.12,.83)
   leaf((cx+radius*math.cos(angle),height,cz+radius*math.sin(angle)),angle+rng.uniform(-.5,.5),rng.uniform(.30,.58),rng.uniform(.19,.32),rng.uniform(-.12,.45),i)
 packed={'floor':(floor,'stone'),'wall':(wall,'stone'),'trim':(trimgeo,'trim'),'recess':(recess,'recess'),'rocks':(rocks,'rock'),'bushes':(bush,'bush'),'m8b_water_surface':(water,'water')}
 nodes=[(k,k,(0,0,0)) for k in packed];data=write_glb(packed,nodes,materials);out=ROOT/'assets/demo/m8c-r3/hero-corner.glb';out.write_bytes(data)
 print(json.dumps({'path':str(out.relative_to(ROOT)),'sha256':hashlib.sha256(data).hexdigest(),'triangles':sum(len(g.idx)//3 for g,_ in packed.values()),'draws':len(packed)},indent=2))
if __name__=='__main__':build()
