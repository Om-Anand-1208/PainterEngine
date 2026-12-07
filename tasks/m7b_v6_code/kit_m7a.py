#!/usr/bin/env python3
"""Generate the M7A stone kit with Python 3 and the original embedded PNG."""
import argparse, copy, hashlib, json, math, random, struct
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
TEXTURE=ROOT/'assets/demo/m4/arch_stipple.png'

def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def cross(a,b): return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def dot(a,b): return sum(x*y for x,y in zip(a,b))
class Geometry:
    def __init__(self): self.pos=[]; self.norm=[]; self.uv=[]; self.idx=[]
    def face(self,poly,center):
        n=cross(sub(poly[1],poly[0]),sub(poly[2],poly[0])); length=math.sqrt(dot(n,n))
        if length<1e-9: raise ValueError('degenerate face')
        facecenter=tuple(sum(p[i] for p in poly)/len(poly) for i in range(3))
        if dot(n,sub(facecenter,center))<0: poly=list(reversed(poly)); n=tuple(-x for x in n)
        n=tuple(x/length for x in n); axis=max(range(3),key=lambda i: abs(n[i])); uvaxes=((2,1),(0,2),(0,1))[axis]
        start=len(self.pos)
        for p in poly: self.pos.append(p); self.norm.append(n); self.uv.append(tuple(p[i]*.5 for i in uvaxes))
        for i in range(1,len(poly)-1): self.idx.extend((start,start+i,start+i+1))
    def prism(self,poly,axis,lo,hi):
        assert hi>lo and len(poly)>=3
        def point(p,v):
            if axis==2:return (p[0],p[1],v)
            if axis==1:return (p[0],v,p[1])
            raise ValueError('axis')
        a=[point(p,lo) for p in poly]; b=[point(p,hi) for p in poly]
        center=tuple(sum(p[i] for p in a+b)/(2*len(poly)) for i in range(3))
        self.face(a,center); self.face(b,center)
        for i in range(len(poly)): j=(i+1)%len(poly); self.face([a[i],a[j],b[j],b[i]],center)
    def box(self,x0,x1,y0,y1,z0,z1,chamfer=0):
        c=min(chamfer,(x1-x0)/4,(z1-z0)/4)
        if c:
            poly=[(x0+c,z0),(x1-c,z0),(x1,z0+c),(x1,z1-c),(x1-c,z1),(x0+c,z1),(x0,z1-c),(x0,z0+c)]
        else: poly=[(x0,z0),(x1,z0),(x1,z1),(x0,z1)]
        self.prism(poly,1,y0,y1)

def make_kit(seed):
    rng=random.Random(seed); out={}
    g=Geometry()
    for row in range(4):
        for col in range(4):
            x0=-2+col; g.box(x0+.018,x0+.982,row*.55+.015,(row+1)*.55-.015,-.3,.3,.045)
    out['wall']=g
    g=Geometry(); g.box(-.36,.36,0,.22,-.36,.36,.06); g.box(-.27,.27,.24,2.55,-.27,.27,.05); g.box(-.38,.38,2.57,2.8,-.38,.38,.06); out['pillar']=g
    g=Geometry()
    for sign in (-1,1):
        a,b=sorted((sign*1.27,sign*1.73)); g.box(a,b,0,1.98,-.32,.32,.035)
    for i in range(11):
        a=i*math.pi/11+.012; b=(i+1)*math.pi/11-.012
        poly=[(1.27*math.cos(a),2+1.27*math.sin(a)),(1.73*math.cos(a),2+1.73*math.sin(a)),(1.73*math.cos(b),2+1.73*math.sin(b)),(1.27*math.cos(b),2+1.27*math.sin(b))]
        g.prism(poly,2,-.32,.32)
    out['arch']=g
    g=Geometry()
    for i in range(5): g.box(-1.2,1.2,0,(i+1)*.22,i*.42,(i+1)*.42-.015,.02)
    out['stairs']=g
    g=Geometry(); g.box(-.94,.94,-.12,0,-.94,.94,.04); out['floor_tile']=g
    g=Geometry()
    for x,z in [(-.38,-.22),(.22,.05),(-.12,.4)]:
        size=rng.uniform(.15,.29); g.box(x-size,x+size,0,rng.uniform(.15,.36),z-size,z+size,.05)
    out['rubble']=g
    return out

def glb(kit,nodes):
    data=bytearray(); views=[]; access=[]; meshes=[]
    def append(raw,target=None):
        data.extend(b'\0'*(-len(data)%4)); offset=len(data); data.extend(raw); v={'buffer':0,'byteOffset':offset,'byteLength':len(raw)}
        if target: v['target']=target
        views.append(v); return len(views)-1
    def acc(values,n,typ,component=5126,target=34962):
        fmt='f' if component==5126 else 'H'; flat=[v for row in values for v in row] if n>1 else values
        raw=struct.pack('<'+str(len(flat))+fmt,*flat); v=append(raw,target)
        a={'bufferView':v,'componentType':component,'count':len(values),'type':typ}
        if typ=='VEC3' and n==3:
            a['min']=[min(p[i] for p in values) for i in range(3)]; a['max']=[max(p[i] for p in values) for i in range(3)]
        access.append(a); return len(access)-1
    for name,g in kit.items():
        pos=acc(g.pos,3,'VEC3'); norm=acc(g.norm,3,'VEC3'); uv=acc(g.uv,2,'VEC2'); idx=acc(g.idx,1,'SCALAR',5123,34963)
        meshes.append({'name':name,'primitives':[{'attributes':{'POSITION':pos,'NORMAL':norm,'TEXCOORD_0':uv},'indices':idx,'material':0}]})
    tex=append(TEXTURE.read_bytes()); names=list(kit)
    doc={'asset':{'version':'2.0','generator':'PainterEngine M7A original kit'},'scene':0,'scenes':[{'nodes':list(range(len(nodes)))}],
         'nodes':[{'name':name,'mesh':names.index(mesh),'translation':list(t)} for name,mesh,t in nodes],
         'meshes':meshes,'materials':[{'name':'approved baked stone','pbrMetallicRoughness':{'baseColorTexture':{'index':0},'metallicFactor':0,'roughnessFactor':1}}],
         'textures':[{'source':0,'sampler':0}],'samplers':[{'magFilter':9729,'minFilter':9987,'wrapS':10497,'wrapT':10497}],
         'images':[{'bufferView':tex,'mimeType':'image/png'}],'buffers':[{'byteLength':len(data)}],'bufferViews':views,'accessors':access}
    j=json.dumps(doc,separators=(',',':'),sort_keys=True).encode(); j+=b' '*(-len(j)%4); data.extend(b'\0'*(-len(data)%4))
    body=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(data),b'BIN\0')+data
    return struct.pack('<4sII',b'glTF',2,len(body)+12)+body

def generate(out,seed):
    kit=make_kit(seed); out.mkdir(parents=True,exist_ok=True)
    assets={k:glb({k:v},[(k,k,(0,0,0))]) for k,v in kit.items()}
    # Reuse four deterministic UV offsets for the original mipmapped stone.
    for i,(u,v) in enumerate(((.19,.37),(.43,.11),(.71,.59)),1):
        variant=copy.deepcopy(kit['floor_tile']); variant.uv=[(x+u,y+v) for x,y in variant.uv]; kit[f'floor_tile_{i}']=variant
    nodes=[]
    for x in range(8):
        for z in range(8): nodes.append((f'floor-{x}-{z}',('floor_tile' if (x+3*z)%4==0 else f'floor_tile_{(x+3*z)%4}'),((x-3.5)*1.92,0,(z-3.5)*1.92)))
    nodes += [('entrance','arch',(0,0,-8.0)),('west-wall','wall',(-4.05,0,-8.0)),('east-wall','wall',(4.05,0,-8.0)),('west-wall-outer','wall',(-8.1,0,-8.0)),('east-wall-outer','wall',(8.1,0,-8.0))]
    for x in (-5.0,5.0):
        for z in (-3.6,2.6):nodes.append((f'pillar-{x}-{z}','pillar',(x,0,z)))
    nodes.append(('stairs','stairs',(0,0,3.0)))
    for i,(x,z) in enumerate([(-6,-5),(-5,5),(5,4),(6,-4),(-2,5)]): nodes.append((f'rubble-{i}','rubble',(x,0,z)))
    assets['ruined_courtyard']=glb(kit,nodes)
    for name,body in assets.items():
        path=out/(name+'.glb')
        if path.exists() and path.read_bytes()!=body: raise FileExistsError(f'refusing to overwrite different file: {path}')
        path.write_bytes(body)
        print(name,'sha256',hashlib.sha256(body).hexdigest(),'bytes',len(body))
    print('seed',seed,'nodes',len(nodes),'unique meshes',len(kit),'submitted triangles',sum(len(kit[m].idx)//3 for _,m,_ in nodes))
if __name__=='__main__':
    ap=argparse.ArgumentParser(); ap.add_argument('--seed',type=int,default=714); ap.add_argument('--output',type=Path,default=ROOT/'assets/demo/m7a'); a=ap.parse_args(); generate(a.output,a.seed)
