#!/usr/bin/env python3
"""Original opaque research geometry; material input paths must be supplied locally."""
import argparse,copy,importlib.util,json,math,random,struct
from pathlib import Path
from PIL import Image
spec=importlib.util.spec_from_file_location('kit',Path(__file__).with_name('generate_m7a.py'));kit=importlib.util.module_from_spec(spec);spec.loader.exec_module(kit)
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def mul(a,t):return tuple(x*t for x in a)
def norm(a):
 n=math.sqrt(kit.dot(a,a));return tuple(x/n for x in a)
def tube(g,a,b,r0,r1):
 axis=norm(kit.sub(b,a)); v=norm(kit.cross(axis,(0,0,1)) if abs(axis[2])<.9 else kit.cross(axis,(0,1,0)));w=kit.cross(axis,v)
 rings=[]
 for center,r in ((a,r0),(b,r1)):
  rings.append([add(center,add(mul(v,math.cos(i*math.tau/7)*r),mul(w,math.sin(i*math.tau/7)*r))) for i in range(7)])
 center=mul(add(a,b),.5);g.face(rings[0],center);g.face(rings[1],center)
 for i in range(7):
  j=(i+1)%7;g.face([rings[0][i],rings[0][j],rings[1][j],rings[1][i]],center)
def leaf(g,base,angle,tilt,length,width):
 d=norm((math.cos(angle)*.7,tilt,math.sin(angle)*.7));side=norm((-math.sin(angle),0,math.cos(angle))); normal=norm(kit.cross(d,side)); center=add(base,mul(d,length*.5)); tip=add(base,mul(d,length)); p=[base,add(center,mul(side,width)),tip,add(center,mul(side,-width))];th=.008; a=[add(q,mul(normal,-th)) for q in p];b=[add(q,mul(normal,th)) for q in p]
 g.face(a,center);g.face(b,center)
 for i in range(4): j=(i+1)%4;g.face([a[i],a[j],b[j],b[i]],center)
def build(seed):
 r=random.Random(seed);trunk=kit.Geometry();leaves=kit.Geometry();vine=kit.Geometry();vleaves=kit.Geometry();moss=kit.Geometry();beam=kit.Geometry()
 tube(trunk,(0,0,0),(.12,2.5,.03),.21,.11);tube(trunk,(.12,2.5,.03),(.18,4.3,.08),.11,.035)
 for j in range(9):
  angle=j*2.399;h=1.65+(j%4)*.49; base=(.06,h,.02);end=(math.cos(angle)*(1.1+(j%3)*.22),h+.7+(j%2)*.35,math.sin(angle)*(1.1+(j%3)*.22)); tube(trunk,base,end,.095,.022)
  for k in range(34):
   t=r.uniform(.35,1);center=add(base,mul(kit.sub(end,base),t)); center=add(center,(r.uniform(-.18,.18),r.uniform(-.12,.23),r.uniform(-.18,.18)));leaf(leaves,center,angle+r.uniform(-1.8,1.8),r.uniform(.2,1.2),r.uniform(.25,.44),r.uniform(.08,.15))
 points=[(-.8+i*.13,2.9-.035*i*i,.36+.03*math.sin(i)) for i in range(9)]
 for a,b in zip(points,points[1:]):tube(vine,a,b,.025,.02)
 for i,base in enumerate(points[1:]):
  for q in (-1,1): leaf(vleaves,base,(i*.9)+(0 if q>0 else math.pi),-.2,.26,.07)
 for i in range(19):
  x=r.uniform(-.8,.8);z=r.uniform(-.4,.4); s=r.uniform(.04,.12); moss.box(x-s,x+s,0,r.uniform(.03,.12),z-s,z+s,.02)
 beam.box(-.15,.15,0,2.4,-.18,.18,.025)
 return {'tree_trunk':trunk,'tree_leaves':leaves,'vine_stem':vine,'vine_leaves':vleaves,'moss':moss,'wood_beam':beam}
def encode(geometry,nodes,stone,bark):
 kit.TEXTURE=stone; b=kit.glb(geometry,nodes); n=struct.unpack_from('<I',b,12)[0];doc=json.loads(b[20:20+n]); pos=20+n;sz=struct.unpack_from('<I',b,pos)[0];raw=bytearray(b[pos+8:pos+8+sz]);raw.extend(b'\0'*(-len(raw)%4));off=len(raw);image=bark.read_bytes();raw.extend(image);view=len(doc['bufferViews']);doc['bufferViews'].append({'buffer':0,'byteOffset':off,'byteLength':len(image)});doc['images'].append({'bufferView':view,'mimeType':'image/png'});doc['textures'].append({'source':1,'sampler':0})
 doc['materials'] += [{'name':'research bark','pbrMetallicRoughness':{'baseColorTexture':{'index':1},'metallicFactor':0,'roughnessFactor':1}},{'name':'opaque leaf','pbrMetallicRoughness':{'baseColorFactor':[.18,.38,.12,1],'metallicFactor':0,'roughnessFactor':1}},{'name':'opaque moss','pbrMetallicRoughness':{'baseColorFactor':[.24,.32,.12,1],'metallicFactor':0,'roughnessFactor':1}}]
 for m in doc['meshes']:
  name=m['name']; m['primitives'][0]['material']=1 if name in ('tree_trunk','vine_stem','wood_beam') else (2 if name in ('tree_leaves','vine_leaves') else (3 if name=='moss' else 0))
 doc['buffers'][0]['byteLength']=len(raw);raw.extend(b'\0'*(-len(raw)%4));j=json.dumps(doc,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4);body=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw;return struct.pack('<4sII',b'glTF',2,len(body)+12)+body
def main():
 p=argparse.ArgumentParser();p.add_argument('--stone',type=Path,required=True);p.add_argument('--bark',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--seed',type=int,default=714);a=p.parse_args()
 for path in (a.stone,a.bark):
  with Image.open(path) as im:
   if im.format!='PNG' or im.mode!='RGB' or im.info.get('icc_profile'): raise ValueError('expected untagged RGB PNG control')
 scene=Path('assets/demo/m7a/ruined_courtyard.glb').read_bytes();n=struct.unpack_from('<I',scene,12)[0];old=json.loads(scene[20:20+n]);geo=kit.make_kit(a.seed)
 for i,(u,v) in enumerate(((.19,.37),(.43,.11),(.71,.59)),1):
  variant=copy.deepcopy(geo['floor_tile']);variant.uv=[(x+u,y+v) for x,y in variant.uv];geo[f'floor_tile_{i}']=variant
 geo.update(build(a.seed));names=[m['name'] for m in old['meshes']];nodes=[(node['name'],names[node['mesh']],tuple(node['translation'])) for node in old['nodes']]
 for i,t in enumerate([(-3.1,0,.0),(3.3,0,-1.3)]):
  nodes.extend([(f'tree-{i}-trunk','tree_trunk',t),(f'tree-{i}-leaves','tree_leaves',t)])
 nodes.extend([('vine-stem','vine_stem',(0,0,-7.65)),('vine-leaves','vine_leaves',(0,0,-7.65)),('moss','moss',(-6,.003,-4)),('beam','wood_beam',(5.7,0,4.4))])
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(encode(geo,nodes,a.stone,a.bark)); print('nodes',len(nodes),'meshes',len(geo),'triangles',sum(len(geo[m].idx)//3 for _,m,_ in nodes))
if __name__=='__main__':main()
