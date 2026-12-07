#!/usr/bin/env python3
"""Original deterministic bounded terrain and strict flat GLB composition.
No runtime dependency or change to earlier assets. Coordinates in metres, Y up.
"""
import argparse, copy, hashlib, json, math, struct
from pathlib import Path
import numpy as np
from PIL import Image
from m7b_v6_geometry import Geometry, write_glb

def smooth(t):
    t=np.clip(t,0,1);return t*t*(3-2*t)

def height(x,z):
    # Keep every courtyard floor tile, root and architecture on a flat foundation.
    edge=np.maximum(np.abs(x),np.abs(z));blend=smooth((edge-5.6)/4.0)
    wave=.32*np.sin(.47*x+.16*z)+.21*np.cos(.68*z-.19*x)+.13*np.sin(1.04*x+.71*z)
    ridge=2.8*np.exp(-((x+8)/6)**2-((z+14)/4)**2)+1.9*np.exp(-((x-11)/5)**2-((z+13)/5)**2)
    return -.145+blend*(wave+ridge)

def ground_image(seed,n=512):
    # Periodic spectral bands, mineral/soil structure and fine brush marks.
    r=np.random.default_rng(seed); y,x=np.mgrid[0:n,0:n]/n*math.tau
    def band(lo,hi,count):
        a=np.zeros((n,n))
        for _ in range(count):
            k,l=r.integers(-hi,hi+1,2)
            if max(abs(k),abs(l))<lo:k=lo
            a+=np.sin(k*x+l*y+r.uniform(0,math.tau))
        return a/math.sqrt(count/2)
    coarse=band(1,4,12);fine=band(10,32,18);grain=band(35,90,15)
    growth=smooth((coarse+.45*fine+.45)/1.8)
    soil=np.array([133.,126.,105.]);grass=np.array([114.,128.,101.]);a=soil+(grass-soil)*growth[...,None]
    a+=(6*coarse+5*fine+2.5*grain)[...,None]
    return Image.fromarray(np.clip(np.rint(a),0,255).astype('uint8'))

def terrain_mesh(n=64,half=16.):
    if not 8<=n<=128 or not 7<=half<=18:raise ValueError('bounded lab only')
    a=np.linspace(-half,half,n+1);x,z=np.meshgrid(a,a);y=height(x,z);eps=.005
    dx=(height(x+eps,z)-height(x-eps,z))/(2*eps);dz=(height(x,z+eps)-height(x,z-eps))/(2*eps)
    normal=np.stack((-dx,np.ones_like(dx),-dz),axis=-1);normal/=np.linalg.norm(normal,axis=-1,keepdims=True)
    g=Geometry();g.pos=list(map(tuple,np.stack((x,y,z),axis=-1).reshape(-1,3)));g.norm=list(map(tuple,normal.reshape(-1,3)));g.uv=list(map(tuple,np.stack((x/3,z/3),axis=-1).reshape(-1,2)))
    for j in range(n):
        for i in range(n):
            k=j*(n+1)+i;g.idx.extend((k,k+n+1,k+1,k+1,k+n+1,k+n+2))
    return g

def unpack(data):
    magic,v,total=struct.unpack_from('<4sII',data);assert (magic,v,total)==(b'glTF',2,len(data))
    n,kind=struct.unpack_from('<I4s',data,12);assert kind==b'JSON';d=json.loads(data[20:20+n]);off=20+n
    s,kind=struct.unpack_from('<I4s',data,off);assert kind==b'BIN\0' and off+8+s==len(data)
    return d,data[off+8:off+8+s]

def pack(d,raw):
    d['buffers']=[{'byteLength':len(raw)}];j=json.dumps(d,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4);raw=bytes(raw)+b'\0'*(-len(raw)%4)
    body=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw
    return struct.pack('<4sII',b'glTF',2,12+len(body))+body

KEYS=('bufferViews','accessors','images','samplers','textures','materials','meshes','nodes')
def merge(*blobs):
    """Only the embedded, flat static subset emitted by project asset generators.
    Reject unsupported input rather than silently dropping semantics.
    """
    d={k:[] for k in KEYS};raw=bytearray()
    allowed=set(KEYS)|{'asset','buffers','scene','scenes'}
    for blob in blobs:
        s,b=unpack(blob)
        if set(s)-allowed or len(s['buffers'])!=1 or s['buffers'][0].get('uri') or len(s['scenes'])!=1 or s.get('scene',0)!=0 or sorted(s['scenes'][0]['nodes'])!=list(range(len(s['nodes']))):raise ValueError('unsupported GLB scene')
        if any(set(n)-{'name','mesh','translation'} for n in s['nodes']):raise ValueError('only flat translations supported')
        offset={k:len(d[k]) for k in KEYS};raw.extend(b'\0'*(-len(raw)%4));base=len(raw);raw.extend(b[:s['buffers'][0]['byteLength']]);s=copy.deepcopy(s)
        def bump(obj,key,group):
            if key in obj:obj[key]+=offset[group]
        for v in s['bufferViews']:
            if v.get('buffer')!=0 or 'extensions' in v:raise ValueError('buffer')
            v['byteOffset']=v.get('byteOffset',0)+base
        for a in s['accessors']:
            if 'sparse' in a or 'extensions' in a:raise ValueError('accessor')
            bump(a,'bufferView','bufferViews')
        for im in s['images']:
            if set(im)-{'name','mimeType','bufferView'} or 'bufferView' not in im:raise ValueError('embedded image only')
            bump(im,'bufferView','bufferViews')
        for t in s['textures']:
            if set(t)-{'name','source','sampler'}:raise ValueError('texture')
            bump(t,'source','images');bump(t,'sampler','samplers')
        for m in s['materials']:
            if set(m)-{'name','pbrMetallicRoughness','alphaMode','alphaCutoff','doubleSided'}:raise ValueError('material')
            p=m.get('pbrMetallicRoughness',{})
            if set(p)-{'baseColorTexture','baseColorFactor','metallicFactor','roughnessFactor'}:raise ValueError('pbr')
            if 'baseColorTexture' in p:
                t=p['baseColorTexture'];
                if set(t)-{'index','texCoord'}:raise ValueError('texture info')
                bump(t,'index','textures')
        for m in s['meshes']:
            if set(m)-{'name','primitives'}:raise ValueError('mesh')
            for p in m['primitives']:
                if set(p)-{'attributes','indices','material','mode'} or p.get('mode',4)!=4:raise ValueError('primitive')
                p['attributes']={k:v+offset['accessors'] for k,v in p['attributes'].items()};bump(p,'indices','accessors');bump(p,'material','materials')
        for n in s['nodes']:bump(n,'mesh','meshes')
        for k in KEYS:d[k].extend(s.get(k,[]))
    d.update(asset={'version':'2.0','generator':'PainterEngine M8A terrain composition'},scene=0,scenes=[{'nodes':list(range(len(d['nodes'])))}]);return pack(d,raw)

def save(path,data):
    if path.exists() and path.read_bytes()!=data:raise FileExistsError(path)
    path.write_bytes(data)

def generate(out,courtyard,seed=801):
    out.mkdir(parents=True,exist_ok=True);g=terrain_mesh();im=ground_image(seed)
    b=write_glb({'terrain':(g,'ground')},[('m8a-ground','terrain',(0,0,0))],{'ground':(im,False)})
    save(out/'terrain.glb',b);combo=merge(Path(courtyard).read_bytes(),b)
    # Reuse complete v6 tree parts, retaining the original source nodes unchanged.
    doc, raw=unpack(combo)
    original={n.get('name'):n for n in doc['nodes']}
    for prefix, x, z, parts in [('west-grove',-8.,-8.,('trunk','leaf0','leaf1','leaf2','leaf3')),
                                 ('east-grove',9.,-9.,('second-trunk','second-leaf0','second-leaf1','second-leaf2','second-leaf3'))]:
        for part in parts:
            if part not in original: raise ValueError('expected committed v6 tree part: '+part)
            node=copy.deepcopy(original[part]); node['name']=prefix+'-'+part
            node['translation']=[x,float(height(x,z)),z]
            doc['scenes'][0]['nodes'].append(len(doc['nodes'])); doc['nodes'].append(node)
    combo=pack(doc,raw);save(out/'valley-courtyard.glb',combo)
    import io
    stream=io.BytesIO();im.save(stream,format='PNG');save(out/'ground.png',stream.getvalue())
    info={'seed':seed,'terrain_vertices':len(g.pos),'terrain_triangles':len(g.idx)//3,'terrain_half_extent':16,'source_courtyard_sha256':hashlib.sha256(Path(courtyard).read_bytes()).hexdigest(),'combined_sha256':hashlib.sha256(combo).hexdigest()}
    save(out/'metrics.json',(json.dumps(info,indent=2)+'\n').encode());print(json.dumps(info,indent=2));return info
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--courtyard',required=True,type=Path);p.add_argument('--output',required=True,type=Path);p.add_argument('--seed',type=int,default=801);a=p.parse_args();generate(a.output,a.courtyard,a.seed)
