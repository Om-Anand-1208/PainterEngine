#!/usr/bin/env python3
"""Deterministic original foliage/stone prototype; no external image inputs."""
import argparse,copy,hashlib,importlib.util,io,json,math,random,struct,tempfile
from pathlib import Path
from PIL import Image,ImageDraw,ImageFilter
import numpy as np
ROOT=Path(__file__).resolve().parents[2]
def load(name,path):
 spec=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
kit=load('kit',ROOT/'tools/assets/generate_m7a.py');veg=load('veg',ROOT/'tools/assets/generate_m7b_vegetation.py')
sprig=load('sprig',ROOT/'tasks/m7b_refine_code/sprig_prototype.py');cards=load('cards',ROOT/'tasks/m7b_refine_code/sprig_cards.py')
def png(im):
 b=io.BytesIO();im.save(b,format='PNG',compress_level=9);return b.getvalue()
def stone(seed):
 r=np.random.default_rng(seed);small=Image.fromarray(r.integers(0,256,(32,32),dtype=np.uint8)).resize((512,512),Image.Resampling.BICUBIC).filter(ImageFilter.GaussianBlur(5)); noise=np.asarray(small,dtype=np.float32);a=np.empty((512,512,3),dtype=np.uint8)
 for c,base in enumerate((164,157,138)):a[:,:,c]=np.clip(base+(noise-128)*.18+r.normal(0,2,(512,512)),0,255)
 im=Image.fromarray(a);d=ImageDraw.Draw(im);rr=random.Random(seed)
 for _ in range(55):
  x=rr.randrange(512);y=rr.randrange(512);n=rr.randint(6,35);color=rr.choice([(142,136,120),(181,174,154),(151,145,128)]);d.line((x,y,x+n,y+rr.randint(-4,4)),fill=color,width=1)
 return im
def bark(seed):
 r=random.Random(seed);im=Image.new('RGB',(512,512),(111,91,65));d=ImageDraw.Draw(im)
 for _ in range(240):
  x=r.randrange(512);ys=r.randrange(-90,480);length=r.randint(40,260);c=r.choice([(73,62,45),(91,71,47),(132,105,69),(151,122,83),(98,82,58)]);d.line([(x+int(3*math.sin((y+_)/37)),y) for y in range(ys,ys+length,8)],fill=c,width=r.randint(1,4))
 return im.filter(ImageFilter.GaussianBlur(.35))
def tree(seed):
 r=random.Random(seed);trunk=kit.Geometry();leaves=[kit.Geometry() for _ in range(4)]
 # One continuous tapered trunk with consistent longitudinal UVs.
 rings=[((0,0,0),.45),((.06,1.1,.02),.34),((-.05,2.5,.04),.27),((.1,3.8,.08),.19),((.15,5,.05),.10),((.12,5.8,.1),.025)]; sides=10
 for (center,rad) in rings:
  for j in range(sides+1):
   angle=j*math.tau/sides;trunk.pos.append((center[0]+rad*math.cos(angle),center[1],center[2]+rad*math.sin(angle)));trunk.norm.append((math.cos(angle),0,math.sin(angle)));trunk.uv.append((j/sides,center[1]/2))
 for k in range(len(rings)-1):
  for j in range(sides):
   a=k*(sides+1)+j;b=a+sides+1;trunk.idx.extend((a,b,a+1,a+1,b,b+1))
 for j in range(8):
  a=j*math.tau/8;veg.tube(trunk,(0,.5,0),(math.cos(a)*.75,0,math.sin(a)*.75),.17,.035)
 for j in range(14):
  angle=j*2.399+r.uniform(-.16,.16);h=2.5+(j%4)*.42;reach=r.uniform(2.3,3.5);base=(0,h,0);middle=(math.cos(angle)*reach*.48,h+r.uniform(.55,.95),math.sin(angle)*reach*.48);end=(math.cos(angle)*reach,h+r.uniform(1.4,2.15),math.sin(angle)*reach)
  veg.tube(trunk,base,middle,.13,.07);veg.tube(trunk,middle,end,.07,.025)
  for k in range(4):
   t=.33+k*.19;anchor=veg.add(middle,veg.mul(kit.sub(end,middle),t));aa=angle+r.uniform(-.85,.85);tip=veg.add(anchor,(math.cos(aa)*r.uniform(.5,.9),r.uniform(.3,.8),math.sin(aa)*r.uniform(.5,.9)));veg.tube(trunk,anchor,tip,.033,.008)
   for n in range(9):
    pos=veg.add(anchor,veg.mul(kit.sub(tip,anchor),.10+n*.105));direction=veg.norm((math.cos(aa+r.uniform(-1,1))*.5,r.uniform(.35,1.0),math.sin(aa+r.uniform(-1,1))*.5));cards.append_card(leaves[r.randrange(4)],pos,direction,r.uniform(.85,1.25),r.uniform(.95,1.5),r.uniform(0,math.tau))
 return {'trunk':trunk,**{f'leaf{i}':g for i,g in enumerate(leaves)}}
def vines(seed):
 r=random.Random(seed);stem=kit.Geometry();leaf=[kit.Geometry() for _ in range(4)]
 for j in range(5):
  points=[(-1.25+j*.53+.11*math.sin(i*.5+j),.15+i*.2,.34+.015*math.sin(i)) for i in range(11)]
  for a,b in zip(points,points[1:]):veg.tube(stem,a,b,.022,.016)
  for i in (2,4,6,8):
   a=points[i];sign=1 if (i//2+j)%2 else -1;b=(a[0]+sign*r.uniform(.18,.32),a[1]+r.uniform(.1,.22),.36);veg.tube(stem,a,b,.012,.005)
   cards.append_card(leaf[r.randrange(4)],b,(sign*.7,.7,0),.24,.35,math.pi/2)
 return {'vine_stem':stem,**{f'vine{i}':g for i,g in enumerate(leaf)}}
def moss(seed):
 r=random.Random(seed);g=kit.Geometry()
 for _ in range(45):
  x=r.uniform(-1.8,1.8);z=r.uniform(-.25,.25);rad=r.uniform(.06,.18);pts=[(x+math.cos(i*math.tau/7)*rad*r.uniform(.7,1.2),z+math.sin(i*math.tau/7)*rad*r.uniform(.5,1)) for i in range(7)];g.prism(pts,1,.01,r.uniform(.025,.065))
 return g
def encode(geometry,nodes,stone_path,bark_data,sprites):
 kit.TEXTURE=stone_path;b=kit.glb(geometry,nodes);n=struct.unpack_from('<I',b,12)[0];doc=json.loads(b[20:20+n]);off=20+n;size=struct.unpack_from('<I',b,off)[0];raw=bytearray(b[off+8:off+8+size])
 for data in [bark_data,*sprites]:
  raw.extend(b'\0'*(-len(raw)%4));start=len(raw);raw.extend(data);view=len(doc['bufferViews']);doc['bufferViews'].append({'buffer':0,'byteOffset':start,'byteLength':len(data)});doc['images'].append({'bufferView':view,'mimeType':'image/png'});doc['textures'].append({'source':len(doc['images'])-1,'sampler':0})
 doc['materials'][0]['name']='original pale stone experimental';doc['materials'].append({'name':'original bark','pbrMetallicRoughness':{'baseColorTexture':{'index':1},'metallicFactor':0,'roughnessFactor':1}})
 for i in range(4):doc['materials'].append({'name':f'original sprig {i}','alphaMode':'MASK','alphaCutoff':.5,'doubleSided':True,'pbrMetallicRoughness':{'baseColorTexture':{'index':2+i},'metallicFactor':0,'roughnessFactor':1}})
 doc['materials'].append({'name':'original moss','pbrMetallicRoughness':{'baseColorFactor':[.18,.28,.08,1],'metallicFactor':0,'roughnessFactor':1}})
 for mesh in doc['meshes']:
  name=mesh['name'];mat=0
  if 'trunk' in name or name=='vine_stem':mat=1
  elif name.startswith('leaf') or name.startswith('vine') and name!='vine_stem':mat=2+int(name[4])
  elif name=='moss':mat=6
  mesh['primitives'][0]['material']=mat
 doc['buffers'][0]['byteLength']=len(raw);raw.extend(b'\0'*(-len(raw)%4));j=json.dumps(doc,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4);body=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw;return struct.pack('<4sII',b'glTF',2,len(body)+12)+body
def generate(out,seed):
 out.mkdir(parents=True,exist_ok=True);imgs=[png(sprig.sprite(seed,i)) for i in range(4)];barkdata=png(bark(seed));stonedata=png(stone(seed))
 # Build in a private temporary file so pre-existing output files cannot be overwritten by the GLB writer.
 with tempfile.TemporaryDirectory() as tmp:
  stonepath=Path(tmp)/'stone.png';stonepath.write_bytes(stonedata);hero=tree(seed);vine=vines(seed);mossgeo=moss(seed);arch=kit.make_kit(714)
  tree_nodes=[(name,name,(0,0,0)) for name in hero];vine_nodes=[(name,name,(0,0,0)) for name in vine]
  scene={**hero,**vine,'moss':mossgeo,'floor_tile':arch['floor_tile'],'wall':arch['wall'],'pillar':arch['pillar'],'rubble':arch['rubble']};nodes=[]
  for x in range(5):
   for z in range(4):nodes.append((f'floor{x}-{z}','floor_tile',((x-2)*1.92,0,(z-1.5)*1.92)))
  nodes.extend([('wall','wall',(0,0,-4)),('pillar','pillar',(2.3,0,-4)),('rubble','rubble',(-1.7,0,-3.2)),('moss','moss',(0,0,-3.5))]);nodes.extend((name,name,(-1.6,0,0)) for name in hero);nodes.extend((name,name,(0,0,-4)) for name in vine)
  # Two smaller trees share geometry; scaling positions in independent meshes keeps GLB transforms restricted to translations.
  for v,scale,where in [(1,.62,(2.8,0,-1.9)),(2,.55,(3.1,0,2))]:
   for name,g in hero.items():
    h=copy.deepcopy(g);h.pos=[tuple(c*scale for c in p) for p in h.pos];key=name+str(v);scene[key]=h;nodes.append((key,key,where))
  outputs={'stone.png':stonedata,'bark.png':barkdata,**{f'sprig-{i}.png':p for i,p in enumerate(imgs)},'tree.glb':encode(hero,tree_nodes,stonepath,barkdata,imgs),'vine.glb':encode(vine,vine_nodes,stonepath,barkdata,imgs),'moss.glb':encode({'moss':mossgeo},[('moss','moss',(0,0,0))],stonepath,barkdata,imgs),'courtyard.glb':encode(scene,nodes,stonepath,barkdata,imgs)}
  for count in (8,32):
   stress=[]
   for index in range(count):
    where=((index%8-3.5)*4.5,0,(index//8-1.5)*4.5)
    stress.extend((f'{name}-{index}',name,where) for name in hero)
   outputs[f'stress-{count}.glb']=encode(hero,stress,stonepath,barkdata,imgs)
  # Same wall geometry, with separately identified historical and CC0 research controls.
  wall={'wall':arch['wall']};wallnodes=[('wall','wall',(0,0,0))]
  kit.TEXTURE=ROOT/'assets/demo/m4/arch_stipple.png';outputs['stone-old.glb']=kit.glb(wall,wallnodes)
  rawpath=Path(tmp)/'cc0-rock.png';Image.open(ROOT/'research/m7b/inputs/Rock001_1K-JPG_Color.jpg').convert('RGB').save(rawpath)
  kit.TEXTURE=rawpath;outputs['stone-raw-control.png']=rawpath.read_bytes();outputs['stone-raw-control.glb']=kit.glb(wall,wallnodes)
  kit.TEXTURE=stonepath;outputs['stone-new.glb']=kit.glb(wall,wallnodes)
  for name,data in outputs.items():
   p=out/name
   if p.exists() and p.read_bytes()!=data:raise FileExistsError(f'refusing to overwrite {p}')
  for name,data in outputs.items():(out/name).write_bytes(data);print(name,len(data),hashlib.sha256(data).hexdigest())
 print('seed',seed,'tree cards',sum(len(hero[f'leaf{i}'].idx)//6 for i in range(4)),'courtyard instances',len(nodes))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,default=ROOT/'assets/demo/m7b-foliage-v4');p.add_argument('--seed',type=int,default=817);a=p.parse_args();generate(a.output,a.seed)
