#!/usr/bin/env python3
"""Original neutral 1.78m adult mannequin, static glTF 2.0; no skinning or explicit anatomy."""
import argparse, math, json, struct, zlib
from pathlib import Path

def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(a):
    l=math.sqrt(dot(a,a));return tuple(x/l for x in a)
class Mesh:
    def __init__(self):self.p=[];self.n=[];self.uv=[];self.i=[]
    def ellipsoid(self,c,r,axis=(0,1,0),sides=12,rings=8):
        up=unit(axis);right=unit(cross(up,(0,0,1) if abs(up[2])<.9 else (1,0,0)));back=cross(right,up)
        def basis(x,y,z):return tuple(right[k]*x+up[k]*y+back[k]*z for k in range(3))
        start=len(self.p)
        def add(theta,phi):
            a=(math.sin(theta)*math.cos(phi),math.cos(theta),math.sin(theta)*math.sin(phi));q=basis(*(a[k]*r[k] for k in range(3)));n=unit(basis(*(a[k]/r[k] for k in range(3))))
            self.p.append(tuple(c[k]+q[k] for k in range(3)));self.n.append(n);self.uv.append((.5,.5))
        add(0,0)
        for j in range(1,rings):
            for k in range(sides):add(math.pi*j/rings,math.tau*k/sides)
        add(math.pi,0);end=len(self.p)-1
        def tri(a,b,c):
            face=cross(sub(self.p[b],self.p[a]),sub(self.p[c],self.p[a]));normal=tuple(self.n[a][k]+self.n[b][k]+self.n[c][k] for k in range(3));self.i.extend((a,b,c) if dot(face,normal)>0 else (a,c,b))
        for k in range(sides):
            n=(k+1)%sides;tri(start,start+1+k,start+1+n)
            for j in range(rings-2):
                a=start+1+j*sides+k;b=start+1+j*sides+n;tri(a,a+sides,b);tri(b,a+sides,b+sides)
            a=start+1+(rings-2)*sides+k;b=start+1+(rings-2)*sides+n;tri(a,end,b)
    def limb(self,a,b,width,depth):
        d=sub(b,a);self.ellipsoid(tuple((x+y)*.5 for x,y in zip(a,b)),(width,math.sqrt(dot(d,d))*.5+.025,depth),d,10,7)

def make():
    m=Mesh();m.ellipsoid((0,1.665,0),(.09,.115,.092),sides=16,rings=12)
    m.ellipsoid((0,1.515,0),(.062,.095,.063));m.ellipsoid((0,1.34,0),(.198,.23,.108),sides=16,rings=10)
    m.ellipsoid((0,1.11,0),(.145,.205,.093));m.ellipsoid((0,.94,0),(.166,.147,.105),sides=16,rings=10)
    for s in [-1,1]:
        m.ellipsoid((s*.19,1.40,0),(.075,.086,.078));m.limb((s*.20,1.40,0),(s*.265,1.15,0),.064,.061);m.ellipsoid((s*.266,1.15,0),(.054,.055,.055));m.limb((s*.265,1.15,0),(s*.292,.91,0),.047,.048);m.ellipsoid((s*.294,.865,0),(.040,.085,.035))
        m.limb((s*.087,.94,0),(s*.106,.51,0),.091,.088);m.ellipsoid((s*.106,.51,0),(.069,.069,.070));m.limb((s*.106,.51,0),(s*.11,.115,0),.065,.065);m.ellipsoid((s*.11,.065,-.041),(.067,.065,.125))
    return m

def png():
    def chunk(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data)&0xffffffff)
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',2,2,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+bytes((183,166,143,255))*2)*2))+chunk(b'IEND',b'')

def glb(m):
    raw=bytearray();views=[];accessors=[]
    def view(data,target=None):
        raw.extend(b'\0'*(-len(raw)%4));v=dict(buffer=0,byteOffset=len(raw),byteLength=len(data));raw.extend(data)
        if target:v['target']=target
        views.append(v);return len(views)-1
    def acc(values,n,kind,component=5126):
        flat=[x for v in values for x in v] if n>1 else values;v=dict(bufferView=view(struct.pack('<'+('f' if component==5126 else 'I')*len(flat),*flat),34962 if component==5126 else 34963),componentType=component,count=len(values),type=kind)
        if kind=='VEC3':v.update(min=[min(p[k] for p in values) for k in range(3)],max=[max(p[k] for p in values) for k in range(3)])
        accessors.append(v);return len(accessors)-1
    p,n,u,i=acc(m.p,3,'VEC3'),acc(m.n,3,'VEC3'),acc(m.uv,2,'VEC2'),acc(m.i,1,'SCALAR',5125);im=view(png());raw.extend(b'\0'*(-len(raw)%4))
    d=dict(asset=dict(version='2.0',generator='PainterEngine neutral mannequin'),scene=0,scenes=[dict(nodes=[0])],nodes=[dict(name='neutral-adult-mannequin',mesh=0)],meshes=[dict(name='mannequin',primitives=[dict(attributes=dict(POSITION=p,NORMAL=n,TEXCOORD_0=u),indices=i,material=0)])],materials=[dict(name='matte-clay',pbrMetallicRoughness=dict(baseColorTexture=dict(index=0),metallicFactor=0,roughnessFactor=1))],images=[dict(bufferView=im,mimeType='image/png')],textures=[dict(source=0,sampler=0)],samplers=[dict(magFilter=9729,minFilter=9987,wrapS=10497,wrapT=10497)],buffers=[dict(byteLength=len(raw))],bufferViews=views,accessors=accessors)
    j=json.dumps(d,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4);chunks=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw;return struct.pack('<4sII',b'glTF',2,len(chunks)+12)+chunks

def validate(m):
    assert len(m.p)==len(m.n)==len(m.uv) and len(m.i)%3==0 and min(m.i)>=0 and max(m.i)<len(m.p)
    assert abs(min(p[1] for p in m.p))<1e-7 and abs(max(p[1] for p in m.p)-1.78)<1e-7
    for n in m.n:assert abs(dot(n,n)-1)<1e-6
    for a,b,c in zip(m.i[::3],m.i[1::3],m.i[2::3]):
        f=cross(sub(m.p[b],m.p[a]),sub(m.p[c],m.p[a]));assert dot(f,f)>1e-15 and dot(f,tuple(m.n[a][k]+m.n[b][k]+m.n[c][k] for k in range(3)))>0
    assert glb(m)==glb(make())
    print(f'PASS deterministic mannequin: {len(m.p)} vertices, {len(m.i)//3} triangles, 1 draw, height 1.78 m, unit normals and outward winding')
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('--output',type=Path,required=True);args=a.parse_args();m=make();validate(m);args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_bytes(glb(m))
