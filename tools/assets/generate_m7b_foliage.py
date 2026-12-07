#!/usr/bin/env python3
"""Original offline M7B foliage experiment. Requires Pillow; no external inputs."""
import argparse,copy,hashlib,importlib.util,io,json,math,random,struct
from pathlib import Path
from PIL import Image,ImageDraw,ImageFilter
ROOT=Path(__file__).resolve().parents[2]
def module(name):
 s=importlib.util.spec_from_file_location(name,Path(__file__).with_name(name+'.py'));m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m
kit=module('generate_m7a');veg=module('generate_m7b_vegetation')
def png(im):
 b=io.BytesIO();im.save(b,format='PNG',compress_level=9);return b.getvalue()
def atlas(seed):
 rng=random.Random(seed); im=Image.new('RGBA',(1024,1024));draw=ImageDraw.Draw(im)
 for row in range(4):
  for col in range(4):
   x=col*256;y=row*256; hue=[(67,113,64),(81,128,68),(49,108,84),(129,146,69)][(row+col)%4]
   # Background RGB is leaf-colored even at alpha zero to reduce filter fringes.
   draw.rectangle((x,y,x+255,y+255),fill=(*hue,0))
   count=3 if row==3 else 1
   for leaf in range(count):
    cx=x+128+(leaf-1)*57 if count==3 else x+128; top=y+30+(leaf%2)*28; bottom=y+222-(leaf%2)*18
    width=(25 if row==2 else 52) if count==1 else 29
    pts=[(cx,bottom)]
    for i in range(1,9):
     t=i/9; w=width*math.sin(math.pi*t)**.8*(1+.07*math.sin(i*2+col));pts.append((cx-w+rng.randint(-3,3),bottom-(bottom-top)*t))
    pts.append((cx+rng.randint(-8,8),top))
    for i in range(8,0,-1):
     t=i/9;w=width*math.sin(math.pi*t)**.8*(1+.07*math.sin(i*2+row));pts.append((cx+w+rng.randint(-3,3),bottom-(bottom-top)*t))
    base=tuple(max(0,min(255,c+rng.randint(-8,8))) for c in hue);draw.polygon(pts,fill=(*base,255))
    draw.line((cx,bottom,cx,top+10),fill=(min(base[0]+30,255),min(base[1]+29,255),min(base[2]+12,255),255),width=3)
    for i in range(2,8):
     t=i/10; yy=bottom-(bottom-top)*t; w=width*math.sin(math.pi*t)*.75
     for side in (-1,1):draw.line((cx,yy,cx+side*w,yy-14),fill=(min(base[0]+20,255),min(base[1]+22,255),min(base[2]+10,255),230),width=2)
 return im

def bark(seed):
 rng=random.Random(seed);im=Image.new('RGB',(512,512),(95,76,54));d=ImageDraw.Draw(im)
 for i in range(180):
  x=rng.randrange(512);width=rng.randint(1,4);base=rng.choice([(61,52,39),(73,61,45),(125,99,66),(142,111,75)]);path=[(x+int(5*math.sin(y/65+i)),y) for y in range(0,513,16)];d.line(path,fill=base,width=width)
 return im.filter(ImageFilter.GaussianBlur(.35))
def card(g,base,angle,tilt,length,width,cell):
 d=veg.norm((math.cos(angle),tilt,math.sin(angle)));side=veg.norm((-math.sin(angle),0,math.cos(angle)));n=veg.norm(kit.cross(side,d));tip=veg.add(base,veg.mul(d,length));pts=[veg.add(base,veg.mul(side,-width)),veg.add(base,veg.mul(side,width)),veg.add(tip,veg.mul(side,width)),veg.add(tip,veg.mul(side,-width))]
 col=cell%4;row=cell//4;u0=(col*256+12)/1024;u1=((col+1)*256-12)/1024;v0=(row*256+12)/1024;v1=((row+1)*256-12)/1024
 start=len(g.pos);g.pos.extend(pts);g.norm.extend([n]*4);g.uv.extend([(u0,v1),(u1,v1),(u1,v0),(u0,v0)]);g.idx.extend((start,start+1,start+2,start,start+2,start+3))
def wall_card(g,base,sign,length,width,cell):
 d=veg.norm((sign,-.55,0));side=veg.norm((.55,sign,0));n=veg.norm(kit.cross(side,d));tip=veg.add(base,veg.mul(d,length));pts=[veg.add(base,veg.mul(side,-width)),veg.add(base,veg.mul(side,width)),veg.add(tip,veg.mul(side,width)),veg.add(tip,veg.mul(side,-width))]
 col=cell%4;row=cell//4;u0=(col*256+12)/1024;u1=((col+1)*256-12)/1024;v0=(row*256+12)/1024;v1=((row+1)*256-12)/1024
 start=len(g.pos);g.pos.extend(pts);g.norm.extend([n]*4);g.uv.extend([(u0,v1),(u1,v1),(u1,v0),(u0,v0)]);g.idx.extend((start,start+1,start+2,start,start+2,start+3))
def geometry(seed):
 rng=random.Random(seed);trunk=kit.Geometry();leaves=kit.Geometry();vine=kit.Geometry();vleaves=kit.Geometry()
 spine=[(0,0,0),(.10,1.5,.03),(-.06,3.0,.08),(.16,4.55,.04),(.03,5.65,.1)]
 for i,(a,b) in enumerate(zip(spine,spine[1:])):veg.tube(trunk,a,b,.32-i*.067,.26-i*.061)
 for k in range(7):
  a=k*math.tau/7;veg.tube(trunk,(0,.42,0),(math.cos(a)*.65,0,math.sin(a)*.65),.14,.045)
 for j in range(13):
  angle=j*2.399; h=2.2+(j%5)*.57; start=(.04,h,.05);mid=(math.cos(angle)*.62,h+.42,math.sin(angle)*.62);end=(math.cos(angle)*(1.35+(j%3)*.22),h+1.05,math.sin(angle)*(1.35+(j%3)*.22));veg.tube(trunk,start,mid,.09,.055);veg.tube(trunk,mid,end,.055,.017)
  for k in range(3):
   aa=angle+(k-1)*.36;base=veg.add(mid,veg.mul(kit.sub(end,mid),.35+.2*k));tip=veg.add(base,(math.cos(aa)*.46,.4+rng.random()*.25,math.sin(aa)*.46));veg.tube(trunk,base,tip,.028,.009)
   for c in range(14):
    pos=veg.add(base,veg.mul(kit.sub(tip,base),.20+.055*c));direction=aa+(c-6.5)*.34;card(leaves,pos,direction,rng.uniform(.25,1.1),rng.uniform(.42,.68),rng.uniform(.16,.25),rng.randrange(16))
 for branch in range(4):
  points=[(-1.0+branch*.6+.09*math.sin(i*.7+branch),3.3-i*.19,.1+.04*math.sin(i)) for i in range(12)]
  for a,b in zip(points,points[1:]):veg.tube(vine,a,b,.021,.017)
  for i,point in enumerate(points[1:-1]):
   wall_card(vleaves,point,1 if i%2 else -1,rng.uniform(.22,.35),rng.uniform(.08,.12),rng.randrange(16))
 return {'foliage_trunk':trunk,'foliage_cards':leaves,'vine_stem':vine,'vine_cards':vleaves}
def encode(geo,nodes,atlas_bytes,bark_bytes,opaque=False):
 b=kit.glb(geo,nodes);n=struct.unpack_from('<I',b,12)[0];doc=json.loads(b[20:20+n]);off=20+n;size=struct.unpack_from('<I',b,off)[0];raw=bytearray(b[off+8:off+8+size])
 for data in (atlas_bytes,bark_bytes):
  raw.extend(b'\0'*(-len(raw)%4));pos=len(raw);raw.extend(data);v=len(doc['bufferViews']);doc['bufferViews'].append({'buffer':0,'byteOffset':pos,'byteLength':len(data)});doc['images'].append({'bufferView':v,'mimeType':'image/png'});doc['textures'].append({'source':len(doc['images'])-1,'sampler':0})
 doc['materials'] += [{'name':'original bark','pbrMetallicRoughness':{'baseColorTexture':{'index':2},'metallicFactor':0,'roughnessFactor':1}},{'name':'original leaf atlas','alphaMode':'OPAQUE' if opaque else 'MASK','alphaCutoff':.5,'doubleSided':True,'pbrMetallicRoughness':{'baseColorTexture':{'index':1},'metallicFactor':0,'roughnessFactor':1}}]
 for mesh in doc['meshes']:
  mesh['primitives'][0]['material']=2 if mesh['name'] in ('foliage_cards','vine_cards') else (1 if mesh['name'] in ('foliage_trunk','vine_stem') else 0)
 doc['buffers'][0]['byteLength']=len(raw);raw.extend(b'\0'*(-len(raw)%4));j=json.dumps(doc,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4);body=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw;return struct.pack('<4sII',b'glTF',2,len(body)+12)+body

def generate(out,seed):
 leaves=atlas(seed);ab=png(leaves);bb=png(bark(seed));geo=geometry(seed);raw=ROOT/'assets/demo/m7a/ruined_courtyard.glb';b=raw.read_bytes();n=struct.unpack_from('<I',b,12)[0];doc=json.loads(b[20:20+n]);names=[m['name'] for m in doc['meshes']];nodes=[(x['name'],names[x['mesh']],tuple(x['translation'])) for x in doc['nodes']];stone=kit.make_kit(714)
 for i,(u,v) in enumerate(((.19,.37),(.43,.11),(.71,.59)),1):
  vgeo=copy.deepcopy(stone['floor_tile']);vgeo.uv=[(x+u,y+v) for x,y in vgeo.uv];stone[f'floor_tile_{i}']=vgeo
 scene={**stone,**geo};tree=[('trunk','foliage_trunk',(0,0,0)),('leaves','foliage_cards',(0,0,0))];vine=[('stem','vine_stem',(0,0,0)),('leaves','vine_cards',(0,0,0))];scene_nodes=nodes+[(name,mesh,(-3,0,0)) for name,mesh,_ in tree]+[(name,mesh,(4,-1.2,-7.65)) for name,mesh,_ in vine]
 outputs={'atlas.png':ab,'bark.png':bb,'tree.glb':encode({k:geo[k] for k in ('foliage_trunk','foliage_cards')},tree,ab,bb),'tree-opaque.glb':encode({k:geo[k] for k in ('foliage_trunk','foliage_cards')},tree,ab,bb,True),'vine.glb':encode({k:geo[k] for k in ('vine_stem','vine_cards')},vine,ab,bb),'courtyard.glb':encode(scene,scene_nodes,ab,bb)}
 out.mkdir(parents=True,exist_ok=True)
 for name,data in outputs.items():
  path=out/name
  if path.exists() and path.read_bytes()!=data:raise FileExistsError(f'refusing to overwrite {path}')
 for name,data in outputs.items():(out/name).write_bytes(data);print(name,len(data),hashlib.sha256(data).hexdigest())
 print('seed',seed,'tree cards',len(geo['foliage_cards'].idx)//6,'vine cards',len(geo['vine_cards'].idx)//6,'courtyard nodes',len(scene_nodes))
if __name__=='__main__':
 ap=argparse.ArgumentParser();ap.add_argument('--seed',type=int,default=817);ap.add_argument('--output',type=Path,default=ROOT/'assets/demo/m7b-foliage-v3');args=ap.parse_args();generate(args.output,args.seed)
