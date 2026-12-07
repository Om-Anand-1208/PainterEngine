#!/usr/bin/env python3
"""V5 spatially grown experimental courtyard, deterministic and offline."""
import argparse,collections,copy,hashlib,importlib.util,json,math,random,struct,tempfile
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
ROOT=Path(__file__).resolve().parents[2]
def load(name,path):
 spec=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
v4=load('refined',ROOT/'tools/assets/generate_m7b_refined.py');growth=load('growth',ROOT/'tasks/m7b_growth_code/crown_growth.py');kit=v4.kit;veg=v4.veg;cards=v4.cards;sprig=v4.sprig

def chains(graph):
 parents=graph['parent'];children=[[] for _ in parents]
 for i,p in enumerate(parents):
  if p>=0:children[p].append(i)
 paths=[];mapping={}
 for i,child in enumerate(children):
  if i and len(children[i])==1:continue
  for c in child:
   raw=[i,c];mapping[c]=len(paths)
   while len(children[raw[-1]])==1:
    nxt=children[raw[-1]][0];raw.append(nxt);mapping[nxt]=len(paths)
   # Bound geometric simplification error, then reproject every attached card.
   def simplify(seq):
    if len(seq)<=2:return seq
    x=np.asarray(graph['positions'][seq[0]]);d=np.asarray(graph['positions'][seq[-1]])-x;den=np.dot(d,d)
    errors=[]
    for node in seq[1:-1]:
     q=np.asarray(graph['positions'][node]);t=np.clip(np.dot(q-x,d)/den,0.,1.);errors.append(float(np.linalg.norm(q-(x+t*d))))
    largest=max(errors)
    if largest<=.04:return [seq[0],seq[-1]]
    at=1+errors.index(largest);return simplify(seq[:at+1])[:-1]+simplify(seq[at:])
   paths.append(simplify(raw))
 return paths,mapping

def project(anchor,path,positions):
 p=np.asarray(anchor);best=None
 for a,b in zip(path,path[1:]):
  x=np.asarray(positions[a]);d=np.asarray(positions[b])-x;t=np.clip(np.dot(p-x,d)/np.dot(d,d),0.,1.);q=x+t*d;dist=float(np.dot(q-p,q-p))
  if best is None or dist<best[0]:best=(dist,q)
 return best[1]

def sweep(g,path,positions,radii,root_distance):
 p=[np.asarray(positions[i],dtype=float) for i in path];sides=6 if max(radii[i] for i in path)>.08 else 4;basis=None;start=len(g.pos)
 for i,center in enumerate(p):
  axis=p[min(i+1,len(p)-1)]-p[max(0,i-1)];axis/=np.linalg.norm(axis)
  if basis is not None:
   basis=basis-axis*np.dot(basis,axis)
   if np.linalg.norm(basis)<1e-5:basis=None
  if basis is None:
   ref=np.array([0.,1.,0.]) if abs(axis[1])<.85 else np.array([1.,0.,0.]);basis=np.cross(axis,ref)
  basis/=np.linalg.norm(basis);other=np.cross(axis,basis)
  for j in range(sides+1):
   a=math.tau*j/sides;n=basis*math.cos(a)+other*math.sin(a);q=center+n*radii[path[i]];g.pos.append(tuple(q));g.norm.append(tuple(n));g.uv.append((j/sides,root_distance[path[i]]*.65))
 for i in range(len(p)-1):
  for j in range(sides):
   a=start+i*(sides+1)+j;b=a+sides+1;g.idx.extend((a,a+1,b,a+1,b+1,b))

def tree(seed,card_scale=1.):
 graph=growth.generate(seed);growth.validate(graph);paths,mapping=chains(graph);g=kit.Geometry();groups=[kit.Geometry() for _ in range(4)]
 root_distance=[0.]*len(graph['positions'])
 for i in range(1,len(root_distance)):
  parent=graph['parent'][i];root_distance[i]=root_distance[parent]+float(np.linalg.norm(np.asarray(graph['positions'][i])-np.asarray(graph['positions'][parent])))
 for path in paths:sweep(g,path,graph['positions'],graph['radius'],root_distance)
 for j in range(7):
  a=math.tau*j/7;veg.tube(g,(0,.35,0),(math.cos(a)*.65,0,math.sin(a)*.65),.14,.025)
 offsets=[]
 for c in graph['cards']:
  anchor=project(c['anchor'],paths[mapping[c['edge']]],graph['positions']);offsets.append(float(np.linalg.norm(anchor-np.asarray(c['anchor']))));cards.append_card(groups[c['sprite']],tuple(anchor),tuple(c['direction']),c['width']*card_scale,c['height']*card_scale,c['roll'])
 print('tree',seed,'nodes',len(graph['positions']),'chains',len(paths),'segments',sum(len(p)-1 for p in paths),'cards',len(graph['cards']),'max attachment displacement',round(max(offsets),5),'triangles',len(g.idx)//3+sum(len(x.idx)//3 for x in groups))
 return {'trunk':g,**{f'leaf{i}':x for i,x in enumerate(groups)}}

def sprite(seed,index):
 if index<2:return sprig.sprite(seed,index)
 rng=random.Random(seed+index*1013);palette=sprig.PALETTES[index];im=Image.new('RGBA',(sprig.N*sprig.S,sprig.N*sprig.S),(*palette[0],0));d=ImageDraw.Draw(im);bend=18 if index==2 else -24
 def stem(t):return (128+bend*math.sin(math.pi*t*.75),232-190*t)
 d.line([sprig.pt(*stem(i/40)) for i in range(41)],fill=(105,103,55,255),width=3*sprig.S)
 for j in range(7):
  t=.16+j*.11;origin=stem(t);side=(-1 if j%2 else 1);angle=-math.pi/2+side*(.8 if index==2 else 1.15);length=30+7*(j%3)
  tip=(origin[0]+math.cos(angle)*length,origin[1]+math.sin(angle)*length);d.line([sprig.pt(*origin),sprig.pt(*tip)],fill=(102,105,52,255),width=2*sprig.S)
  for k in (.4,.75):
   base=(origin[0]+(tip[0]-origin[0])*k,origin[1]+(tip[1]-origin[1])*k)
   for sign in (-1,1):sprig.leaf(im,rng,base,angle+sign*.65,18+6*(1-t),5 if index==2 else 9,palette)
  sprig.leaf(im,rng,tip,angle,23,5 if index==2 else 10,palette)
 im=im.resize((256,256),Image.Resampling.LANCZOS);return sprig.dilate_rgb(im)

def stone(seed):
 rng=np.random.default_rng(seed);noise=rng.normal(0,2.1,(512,512));arr=np.empty((512,512,3),dtype=np.uint8)
 for c,base in enumerate((173,165,146)):arr[:,:,c]=np.clip(base+noise,0,255)
 im=Image.fromarray(arr);d=ImageDraw.Draw(im);r=random.Random(seed)
 for _ in range(230):
  x=r.randrange(512);y=r.randrange(512);length=r.randint(5,48);col=r.choice([(154,148,133),(185,177,158),(163,157,140)]);d.line([(x,y),(x+length,y+r.randint(-3,4))],fill=col,width=1)
 for _ in range(25):
  x=r.randrange(512);y=r.randrange(512);p=[(x,y)]
  for k in range(r.randint(3,9)):x+=r.randint(2,8);y+=r.randint(-3,3);p.append((x,y))
  d.line(p,fill=(142,135,122),width=1)
 return im.filter(ImageFilter.GaussianBlur(.35))

def bark_texture(seed):
 r=random.Random(seed);im=Image.new('RGB',(512,512),(114,92,68));d=ImageDraw.Draw(im)
 # Long curved fissures follow the grain; duplicate across the horizontal wrap seam.
 for i in range(170):
  x=r.randrange(512);phase=r.uniform(0,math.tau);amplitude=r.uniform(1,5);width=r.choice((1,1,2,3));color=r.choice([(73,61,46),(90,72,50),(135,108,76),(150,123,86),(100,81,57)])
  for wrap in (-512,0,512):d.line([(x+wrap+amplitude*math.sin(y/80+phase)+2*math.sin(y/23+phase),y) for y in range(0,513,8)],fill=color,width=width)
 for _ in range(260):
  x=r.randrange(512);y=r.randrange(512);d.line((x,y,x+r.randint(-2,2),y+r.randint(8,30)),fill=r.choice([(100,80,57),(130,104,72),(83,69,50)]),width=1)
 return im.filter(ImageFilter.GaussianBlur(.3))
def moss_texture(seed):
 r=random.Random(seed);im=Image.new('RGBA',(256,256),(35,63,30,0));d=ImageDraw.Draw(im)
 for _ in range(1500):
  x=r.gauss(128,42);y=r.gauss(128,38);size=r.randint(1,4)
  if ((x-128)/110)**2+((y-128)/100)**2<1:d.ellipse((x-size,y-size,x+size,y+size),fill=(*r.choice([(72,101,42),(92,119,47),(52,86,39),(118,126,56)]),255))
 return sprig.dilate_rgb(im.filter(ImageFilter.GaussianBlur(.5)))
def moss_mesh(seed):
 r=random.Random(seed);g=kit.Geometry()
 for _ in range(28):
  x=r.uniform(-1.9,1.9);z=r.uniform(-.24,.24);w=r.uniform(.17,.38);h=r.uniform(.10,.24);i=len(g.pos);g.pos += [(x-w,.014,z-h),(x-w,.014,z+h),(x+w,.014,z+h),(x+w,.014,z-h)];g.norm += [(0,1,0)]*4;g.uv += [(0,0),(0,1),(1,1),(1,0)];g.idx += [i,i+1,i+2,i,i+2,i+3]
 return g

def vine(seed):
 r=random.Random(seed);g=kit.Geometry();leaves=[kit.Geometry() for _ in range(4)]
 # Main meander and attached asymmetric lateral shoots on the wall front.
 p=[(-1.65+i*.25,1.05+.38*math.sin(i*.32)+.06*math.sin(i*.9),.33) for i in range(15)]
 for a,b in zip(p,p[1:]):veg.tube(g,a,b,.026,.021)
 for i in (1,2,4,5,7,8,10,12,13):
  a=p[i];sgn=1 if i%3 else -1;mid=(a[0]+r.uniform(.05,.19)*sgn,a[1]+r.uniform(.22,.40),.34);end=(mid[0]+r.uniform(.1,.25)*sgn,mid[1]+r.uniform(.12,.35),.34)
  veg.tube(g,a,mid,.014,.010);veg.tube(g,mid,end,.010,.004)
  for t in (.4,.8,1.):
   anchor=veg.add(mid,veg.mul(kit.sub(end,mid),t));direction=veg.norm((sgn*r.uniform(.25,.75),r.uniform(.3,.9),.05));cards.append_card(leaves[r.randrange(4)],anchor,direction,.25,.38,math.pi/2)
 return {'vine_stem':g,**{f'vine{i}':g for i,g in enumerate(leaves)}}

def encode(geometry,nodes,stonepath,bark,sprites,moss):
 b=v4.encode(geometry,nodes,stonepath,bark,sprites);n=struct.unpack_from('<I',b,12)[0];doc=json.loads(b[20:20+n]);off=20+n;sz=struct.unpack_from('<I',b,off)[0];raw=bytearray(b[off+8:off+8+sz]);raw.extend(b'\0'*(-len(raw)%4));start=len(raw);raw.extend(moss);view=len(doc['bufferViews']);doc['bufferViews'].append({'buffer':0,'byteOffset':start,'byteLength':len(moss)});doc['images'].append({'bufferView':view,'mimeType':'image/png'});tex=len(doc['textures']);doc['textures'].append({'source':len(doc['images'])-1,'sampler':0});mat=len(doc['materials']);doc['materials'].append({'name':'original textured moss','alphaMode':'MASK','alphaCutoff':.5,'doubleSided':True,'pbrMetallicRoughness':{'baseColorTexture':{'index':tex},'metallicFactor':0,'roughnessFactor':1}})
 for m in doc['meshes']:
  if m['name']=='moss':m['primitives'][0]['material']=mat
 doc['buffers'][0]['byteLength']=len(raw);raw.extend(b'\0'*(-len(raw)%4));j=json.dumps(doc,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4);body=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw;return struct.pack('<4sII',b'glTF',2,len(body)+12)+body

def generate(out,seed,card_scale):
 out.mkdir(parents=True,exist_ok=True);sprites=[v4.png(sprite(seed,i)) for i in range(4)];bark=v4.png(bark_texture(seed));rock=v4.png(stone(seed));moss=v4.png(moss_texture(seed));hero=tree(seed,card_scale);arch=kit.make_kit(714);vines=vine(seed);mg=moss_mesh(seed)
 with tempfile.TemporaryDirectory() as tmp:
  rockpath=Path(tmp)/'stone.png';rockpath.write_bytes(rock);path=kit.Geometry()
  for k in range(8):
   z=3.0-k*.95;x=.12*math.sin(k*1.7);path.box(x-.58,x+.58,.018,.055,z-.38,z+.38,.09)
  scene={**hero,**vines,'moss':mg,'arch':arch['arch'],'wall':arch['wall'],'floor_tile':arch['floor_tile'],'rubble':arch['rubble'],'path':path};nodes=[]
  for x in range(5):
   for z in range(4):nodes.append((f'floor-{x}-{z}','floor_tile',((x-2)*1.92,0,(z-1.5)*1.92)))
  nodes.extend([('arch','arch',(0,0,-4.5)),('wall','wall',(4.05,0,-4.5)),('wall2','wall',(-4.05,0,-4.5)),('rubble','rubble',(-2.3,0,-3.5)),('rubble2','rubble',(3.0,0,-3.6)),('moss','moss',(0,0,-3.85)),('moss-root','moss',(-2.6,0,-.2)),('moss-wall','moss',(3.8,0,-3.85)),('path','path',(0,0,0))]);nodes.extend((k,k,(-2.6,0,-.2)) for k in hero);nodes.extend((k,k,(4.05,0,-4.5)) for k in vines)
  for v,other,scale,where in [(1,seed+4,.70,(3.8,0,-2.3)),(2,seed+124,.56,(2.8,0,2.8))]:
   for name,g in tree(other,card_scale).items():
    g.pos=[tuple(v*scale for v in p) for p in g.pos];key=name+str(v);scene[key]=g;nodes.append((key,key,where))
  outputs={'stone.png':rock,'bark.png':bark,'moss.png':moss,**{f'sprig-{i}.png':v for i,v in enumerate(sprites)},'tree.glb':encode(hero,[(k,k,(0,0,0)) for k in hero],rockpath,bark,sprites,moss),'courtyard.glb':encode(scene,nodes,rockpath,bark,sprites,moss),'vine.glb':encode(vines,[(k,k,(0,0,0)) for k in vines],rockpath,bark,sprites,moss),'moss.glb':encode({'moss':mg},[('moss','moss',(0,0,0))],rockpath,bark,sprites,moss)}
  for count in (8,32):
   group=[]
   for i in range(count):group.extend((f'{name}-{i}',name,((i%8-3.5)*4.5,0,(i//8-1.5)*4.5)) for name in hero)
   outputs[f'stress-{count}.glb']=encode(hero,group,rockpath,bark,sprites,moss)
  wall={'wall':arch['wall']};wn=[('wall','wall',(0,0,0))];kit.TEXTURE=ROOT/'assets/demo/m7b-foliage-v4/stone.png';outputs['stone-v4.glb']=kit.glb(wall,wn);kit.TEXTURE=rockpath;outputs['stone-v5.glb']=kit.glb(wall,wn)
  for name,data in outputs.items():
   p=out/name
   if p.exists() and p.read_bytes()!=data:raise FileExistsError(f'refusing overwrite {p}')
  for name,data in outputs.items():(out/name).write_bytes(data);print(name,len(data),hashlib.sha256(data).hexdigest())
 print('seed',seed,'card scale',card_scale,'courtyard nodes',len(nodes))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,default=ROOT/'assets/demo/m7b-foliage-v5');p.add_argument('--seed',type=int,default=817);p.add_argument('--card-scale',type=float,default=1.2);a=p.parse_args();generate(a.output,a.seed,a.card_scale)
