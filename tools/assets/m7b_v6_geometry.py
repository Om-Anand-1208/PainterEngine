"""Geometry/GLB writer for the engine's restricted static glTF subset."""
import io,json,math,struct
import numpy as np
from generate_m7a import Geometry

def unit(x):
    x=np.asarray(x,float);n=np.linalg.norm(x)
    if n<1e-9:raise ValueError('zero vector')
    return x/n

def sweep(g,points,radii,sides=8,uv0=0.):
    """Parallel-transport ring frame; open junctions are NOT welded."""
    p=np.asarray(points,float);r=np.asarray(radii,float)
    if len(p)<2 or len(p)!=len(r) or min(r)<=0 or sides<3:raise ValueError('bad sweep')
    i0=len(g.pos);basis=None;length=uv0
    for i,c in enumerate(p):
        if i:length+=np.linalg.norm(c-p[i-1])
        axis=unit(p[min(i+1,len(p)-1)]-p[max(0,i-1)])
        if basis is not None:basis=basis-axis*np.dot(basis,axis)
        if basis is None or np.linalg.norm(basis)<1e-5:basis=np.cross(axis,[0,1,0] if abs(axis[1])<.85 else [1,0,0])
        basis=unit(basis);other=np.cross(axis,basis)
        for j in range(sides+1):
            a=math.tau*j/sides;n=basis*math.cos(a)+other*math.sin(a)
            g.pos.append(tuple(c+n*r[i]));g.norm.append(tuple(n));g.uv.append((j/sides,length*.65))
    for i in range(len(p)-1):
        for j in range(sides):
            a=i0+i*(sides+1)+j;b=a+sides+1;g.idx.extend((a,a+1,b,a+1,b+1,b))

def simplify(points,tol=.04):
    p=np.asarray(points);d=p[-1]-p[0];n=np.dot(d,d)
    if len(p)<=2:return [0,len(p)-1]
    t=np.clip((p[1:-1]-p[0])@d/max(n,1e-20),0,1);err=np.linalg.norm(p[1:-1]-(p[0]+t[:,None]*d),axis=1);i=int(err.argmax())+1
    if err[i-1]<=tol:return [0,len(p)-1]
    return simplify(p[:i+1],tol)[:-1]+[i+k for k in simplify(p[i:],tol)]

def chains(graph):
    parent=graph['parent'];p=np.asarray(graph['positions']);children=[[] for _ in parent];paths=[];mapping={}
    for i,a in enumerate(parent):
        if a>=0:children[a].append(i)
    for i,child in enumerate(children):
        if i and len(child)==1:continue
        for c in child:
            raw=[i,c];mapping[c]=len(paths)
            while len(children[raw[-1]])==1:
                nxt=children[raw[-1]][0];raw.append(nxt);mapping[nxt]=len(paths)
            paths.append([raw[k] for k in simplify(p[raw])])
    return paths,mapping

def project(anchor,path,p):
    x=np.asarray(anchor);best=None
    for a,b in zip(path,path[1:]):
        d=p[b]-p[a];q=p[a]+np.clip(np.dot(x-p[a],d)/np.dot(d,d),0,1)*d;err=np.linalg.norm(q-x)
        if best is None or err<best[0]:best=(err,q)
    return best[1]

def png(im):
    b=io.BytesIO();im.save(b,format='PNG',compress_level=9);return b.getvalue()

def write_glb(meshes,nodes,materials):
    """meshes: name -> (Geometry, material name); materials: name -> (PIL image, is_mask)."""
    raw=bytearray();views=[];acc=[];out=[];images=[];textures=[];mats=[];names=list(materials)
    def view(data,target=None):
        raw.extend(b'\0'*(-len(raw)%4));v={'buffer':0,'byteOffset':len(raw),'byteLength':len(data)};raw.extend(data)
        if target:v['target']=target
        views.append(v);return len(views)-1
    def accessor(a,dtype,typ,component,target):
        a=np.asarray(a,dtype=dtype);v={'bufferView':view(a.tobytes(),target),'componentType':component,'count':len(a),'type':typ}
        if typ=='VEC3':v.update(min=a.min(0).tolist(),max=a.max(0).tolist())
        acc.append(v);return len(acc)-1
    for name,(im,mask) in materials.items():
        i=len(images);images.append({'bufferView':view(png(im)),'mimeType':'image/png'});textures.append({'source':i,'sampler':1 if mask else 0});m={'name':name,'pbrMetallicRoughness':{'baseColorTexture':{'index':i},'metallicFactor':0,'roughnessFactor':1}}
        if mask:m.update(alphaMode='MASK',alphaCutoff=.5,doubleSided=True)
        mats.append(m)
    for name,(g,mat) in meshes.items():
        if not g.idx or len(g.pos)!=len(g.norm) or len(g.pos)!=len(g.uv):raise ValueError(name)
        if min(g.idx)<0 or max(g.idx)>=len(g.pos):raise ValueError('bad index')
        for arr in (g.pos,g.norm,g.uv):
            if not np.isfinite(arr).all():raise ValueError('nonfinite geometry')
        attrs={k:accessor(a,'<f4',typ,5126,34962) for k,a,typ in [('POSITION',g.pos,'VEC3'),('NORMAL',g.norm,'VEC3'),('TEXCOORD_0',g.uv,'VEC2')]}
        idx=accessor(g.idx,'<u4','SCALAR',5125,34963);out.append({'name':name,'primitives':[{'attributes':attrs,'indices':idx,'material':names.index(mat)}]})
    keys=list(meshes);doc={'asset':{'version':'2.0','generator':'PainterEngine v6 candidate'},'scene':0,'scenes':[{'nodes':list(range(len(nodes)))}],'nodes':[{'name':n,'mesh':keys.index(m),'translation':list(t)} for n,m,t in nodes],'meshes':out,'materials':mats,'images':images,'textures':textures,'samplers':[{'magFilter':9729,'minFilter':9987,'wrapS':10497,'wrapT':10497},{'magFilter':9729,'minFilter':9987,'wrapS':33071,'wrapT':33071}],'buffers':[{'byteLength':len(raw)}],'bufferViews':views,'accessors':acc}
    j=json.dumps(doc,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4);raw.extend(b'\0'*(-len(raw)%4));b=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw;return struct.pack('<4sII',b'glTF',2,len(b)+12)+b
