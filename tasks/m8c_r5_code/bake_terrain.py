"""Offline terrain material study for the R4 jungle. No engine or shader changes.
Uses existing GLB albedos; positions, normals, indices and node transforms remain.
Output is a separate GLB. Never modify the input.
"""
import argparse, hashlib, io, json, math, struct
from pathlib import Path
import numpy as np
from PIL import Image
NAMES=('terrain_grass','terrain_sand','terrain_mountain')
def read_glb(path):
    raw=path.read_bytes()
    if len(raw)<28 or struct.unpack_from('<4sII',raw)!=(b'glTF',2,len(raw)):
        raise ValueError('not a complete GLB2')
    n,tag=struct.unpack_from('<I4s',raw,12)
    if tag!=b'JSON':raise ValueError('missing JSON')
    doc=json.loads(raw[20:20+n]); off=20+n
    m,tag=struct.unpack_from('<I4s',raw,off)
    if tag!=b'BIN\0' or off+8+m!=len(raw):raise ValueError('unexpected GLB chunks')
    if len(doc['buffers'])!=1 or 'uri' in doc['buffers'][0]:raise ValueError('external buffer')
    return doc,bytearray(raw[off+8:off+8+doc['buffers'][0]['byteLength']])
def write_glb(path,doc,blob):
    doc['buffers'][0]['byteLength']=len(blob)
    j=json.dumps(doc,separators=(',',':')).encode();j+=b' '*(-len(j)%4)
    b=bytes(blob)+b'\0'*(-len(blob)%4)
    path.write_bytes(struct.pack('<4sII',b'glTF',2,28+len(j)+len(b))+struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(b),b'BIN\0')+b)
def append_view(doc,blob,data,target=None):
    blob.extend(b'\0'*(-len(blob)%4));off=len(blob);blob.extend(data)
    v=dict(buffer=0,byteOffset=off,byteLength=len(data))
    if target is not None:v['target']=target
    doc['bufferViews'].append(v);return len(doc['bufferViews'])-1
def read_positions(doc,blob,index):
    a=doc['accessors'][index];v=doc['bufferViews'][a['bufferView']]
    if a['componentType']!=5126 or a['type']!='VEC3' or 'sparse' in a:
        raise ValueError('expected ordinary float VEC3 positions')
    stride=v.get('byteStride',12);off=v.get('byteOffset',0)+a.get('byteOffset',0)
    if stride<12 or off+(a['count']-1)*stride+12>v.get('byteOffset',0)+v['byteLength']:
        raise ValueError('invalid position range')
    p=np.ndarray((a['count'],3),dtype='<f4',buffer=blob,offset=off,strides=(stride,4)).copy()
    if not np.isfinite(p).all():raise ValueError('nonfinite position')
    return p
def texture(doc,blob,mat):
    t=doc['materials'][mat]['pbrMetallicRoughness']['baseColorTexture']
    if t.get('texCoord',0)!=0 or 'extensions' in t:raise ValueError('unexpected texture transform')
    image=doc['images'][doc['textures'][t['index']]['source']]
    v=doc['bufferViews'][image['bufferView']];off=v.get('byteOffset',0)
    im=Image.open(io.BytesIO(bytes(blob[off:off+v['byteLength']]))).convert('RGB')
    factor=np.asarray(doc['materials'][mat]['pbrMetallicRoughness'].get('baseColorFactor',[1,1,1,1]),dtype=np.float32)
    if factor.shape!=(4,) or not np.isfinite(factor).all() or np.any(factor<0) or np.any(factor>1) or factor[3]!=1:
        raise ValueError('unexpected terrain factor')
    return to_linear(np.asarray(im,dtype=np.float32)/255)*factor[:3]
def to_linear(x):
    return np.where(x<=.04045,x/12.92,((x+.055)/1.055)**2.4)
def to_srgb(x):
    x=np.clip(x,0,1)
    return np.where(x<=.0031308,12.92*x,1.055*x**(1/2.4)-.055)
def smooth(a,b,x):
    t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
def periodic_sample(img,u,v):
    h,w=img.shape[:2];x=u*w-.5;y=v*h-.5
    i=np.floor(x).astype(np.int32);j=np.floor(y).astype(np.int32)
    f=(x-i)[...,None];g=(y-j)[...,None]
    return ((1-g)*((1-f)*img[j%h,i%w]+f*img[j%h,(i+1)%w])
          +g*((1-f)*img[(j+1)%h,i%w]+f*img[(j+1)%h,(i+1)%w]))
def weights(x,z):
    # Continuous world-space masks. Same irregular radius as R4 profile.
    theta=np.arctan2(z/6.6,x/8)
    r=np.hypot(x/8,z/6.6)/(1+.045*np.sin(3*theta+.7)+.03*np.cos(5*theta-.4))
    edge=np.maximum(abs(x),abs(z))
    # Broad mottling only: deliberately no added baked sunlight or AO.
    n=.55*np.sin(x*1.35+z*.75)+.30*np.cos(z*2.2-x*.55)+.15*np.sin(x*3.1+z*2.8)
    sand=1-smooth(1.09,1.25,r+.036*n)
    stone=smooth(15.0,17.6,edge+.7*n)*(1-sand)
    grass=1-sand-stone
    return grass,sand,stone
def bake(sources,size):
    # Block rows to bound transient RAM. Output is base colour, encoded sRGB.
    result=np.empty((size,size,3),dtype=np.uint8)
    axis=((np.arange(size,dtype=np.float32)+.5)/size)*38-19
    for first in range(0,size,64):
        x,z=np.meshgrid(axis,axis[first:first+64])
        ws=weights(x,z);rgb=np.zeros((*x.shape,3),np.float32)
        for source,weight in zip(sources,ws):
            rgb+=periodic_sample(source,x/3,z/3)*weight[...,None]
        result[first:first+len(z)]=np.rint(to_srgb(rgb)*255).astype(np.uint8)
    return Image.fromarray(result,'RGB')
def convert(src,dst,size):
    if src.resolve()==dst.resolve():raise ValueError('refuse overwrite input')
    if dst.exists():raise ValueError('candidate already exists; choose a new path')
    doc,blob=read_glb(src); originals=bytes(blob)
    found={}
    for k,m in enumerate(doc['meshes']):
        if m.get('name') not in NAMES:continue
        if len(m['primitives'])!=1 or m['name'] in found:raise ValueError('unexpected terrain mesh')
        # R4 terrain is already in world coordinates, untransformed.
        nodes=[n for n in doc['nodes'] if n.get('mesh')==k]
        if len(nodes)!=1:raise ValueError('terrain instance count')
        n=nodes[0]
        if ('matrix' in n or n.get('translation',[0,0,0])!=[0,0,0]
            or n.get('scale',[1,1,1])!=[1,1,1] or n.get('rotation',[0,0,0,1])!=[0,0,0,1]):
            raise ValueError('unexpected terrain transform')
        if any(n is doc['nodes'][i] for node in doc['nodes'] for i in node.get('children',[])):
            raise ValueError('terrain has parent; inspect world transform')
        found[m['name']]=m['primitives'][0]
    if set(found)!=set(NAMES):raise ValueError('expected all 3 named R4 terrain meshes')
    sources=[texture(doc,blob,found[n]['material']) for n in NAMES]
    atlas=bake(sources,size)
    stream=io.BytesIO();atlas.save(stream,format='PNG')
    view=append_view(doc,blob,stream.getvalue())
    doc['images'].append(dict(bufferView=view,mimeType='image/png',name='r5-ground-baked'))
    doc.setdefault('samplers',[]).append(dict(wrapS=33071,wrapT=33071,magFilter=9729,minFilter=9987))
    doc['textures'].append(dict(source=len(doc['images'])-1,sampler=len(doc['samplers'])-1))
    ti=len(doc['textures'])-1
    import copy
    # Preserve every nonterrain material, even if sandstone is shared by ruins.
    for n in NAMES:
        p=found[n]; a=p['attributes'];pos=read_positions(doc,blob,a['POSITION'])
        if np.max(abs(pos[:,[0,2]]))>19.001:raise ValueError('terrain beyond expected bounds')
        uv=np.ascontiguousarray((pos[:,[0,2]]+19)/38,dtype='<f4')
        v=append_view(doc,blob,uv.tobytes(),34962)
        doc['accessors'].append(dict(bufferView=v,componentType=5126,count=len(uv),type='VEC2'))
        a['TEXCOORD_0']=len(doc['accessors'])-1
        mat=copy.deepcopy(doc['materials'][p['material']])
        mat['name']='r5-'+n
        mat['pbrMetallicRoughness']['baseColorTexture']=dict(index=ti)
        mat['pbrMetallicRoughness']['baseColorFactor']=[1,1,1,1]
        doc['materials'].append(mat);p['material']=len(doc['materials'])-1
    assert bytes(blob[:len(originals)])==originals
    dst.parent.mkdir(parents=True,exist_ok=True)
    write_glb(dst,doc,blob)
    preview=dst.with_suffix('.terrain.png');atlas.save(preview)
    print(json.dumps({'source_sha256':hashlib.sha256(src.read_bytes()).hexdigest(),
      'candidate_sha256':hashlib.sha256(dst.read_bytes()).hexdigest(),
      'atlas_size':size,'original_binary_prefix_unchanged':True,
      'note':'Offline asset candidate; original unused texture bytes remain in GLB. Not a memory optimization.'},indent=2))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path)
    p.add_argument('--size',type=int,choices=[1024,2048],default=1024);a=p.parse_args()
    convert(a.source,a.output,a.size)
