#!/usr/bin/env python3
"""Original hand-shaped distant layers, a MASK-only parallax experiment.
No tutorial or private reference pixels are used. Static world-space cards
make movement limitations visible; this is not a complete sky solution.
"""
from pathlib import Path
import sys,hashlib,json
from PIL import Image,ImageDraw,ImageFilter
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'tasks/m8c_r2_code'))
from mesh_v6 import Geometry,write_glb

def make(out):
 out.mkdir(parents=True,exist_ok=True);w,h=1024,512
 cloud=Image.new('RGBA',(w,h),(230,240,248,0));d=ImageDraw.Draw(cloud)
 # Manually placed clusters, each with a cool, unobtrusive lower edge.
 for x,y,s in [(80,105,.9),(350,70,1.1),(700,140,.85),(910,65,.65)]:
  def ellipse(dx,dy,rx,ry,c):d.ellipse((x+(dx-rx)*s,y+(dy-ry)*s,x+(dx+rx)*s,y+(dy+ry)*s),fill=c)
  for dx,dy,rx,ry in [(-90,25,80,28),(-45,0,55,48),(15,-15,68,63),(80,12,67,38),(130,30,52,23)]:ellipse(dx,dy,rx,ry,(202,224,240,255))
  for dx,dy,rx,ry in [(-55,-4,52,30),(8,-20,54,49),(60,0,52,28)]:ellipse(dx,dy,rx,ry,(247,250,247,255))
 hills=Image.new('RGBA',(w,h),(70,130,150,0));d=ImageDraw.Draw(hills)
 d.polygon([(0,460),(0,365),(80,290),(145,320),(225,210),(292,280),(365,237),(435,323),(520,265),(600,310),(675,220),(735,285),(810,200),(880,300),(940,250),(1024,330),(1024,512),(0,512)],fill=(112,168,181,255))
 d.polygon([(0,470),(0,420),(95,370),(170,405),(270,330),(345,410),(430,350),(530,414),(620,340),(710,400),(805,325),(910,395),(1024,342),(1024,512),(0,512)],fill=(72,134,147,255))
 # Vertical terrain accents are intentionally sparse, not photographic copies.
 for x,y in [(220,235),(271,300),(665,245),(811,223),(840,260)]:
  d.polygon([(x,y),(x+12,y+18),(x+15,412),(x-5,420)],fill=(147,190,190,255))
 def quad(z,y0,y1):
  g=Geometry();g.pos=[(-20,y0,z),(20,y0,z),(20,y1,z),(-20,y1,z)];g.norm=[(0,0,1)]*4;g.uv=[(0,1),(1,1),(1,0),(0,0)];g.idx=[0,1,2,0,2,3];return g
 mats={'clouds':(cloud,True),'landforms':(hills,True)};meshes={'m8cr2_cloud_cards':(quad(-32,2,17),'clouds'),'m8cr2_distant_land':(quad(-26,-2,12),'landforms')}
 data=write_glb(meshes,[(k,k,(0,0,0)) for k in meshes],mats);p=out/'layered-backdrop.glb';p.write_bytes(data);cloud.save(out/'clouds.png');hills.save(out/'landforms.png')
 meta={'glb_sha256':hashlib.sha256(data).hexdigest(),'draws':2,'triangles':4,'limitations':'static world cards; binary MASK; no camera-following, depth-aware cloud volume or motion'};(out/'manifest.json').write_text(json.dumps(meta,indent=2)+'\n');print(json.dumps(meta))
if __name__=='__main__':
 import argparse
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);make(p.parse_args().output)
