#!/usr/bin/env python3
"""Independent CPU triangle rasterizer for generated GLBs. Orthographic, base texture
bilinear, alpha cutoff, depth test, simple linear Lambert. No Vulkan, no shadows,
no mips, no culling, no perspective: intended only for matched shape/material comparisons.
"""
import argparse,io,json,math,struct
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw

def read_glb(path):
    b=Path(path).read_bytes();magic,version,length=struct.unpack_from('<4sII',b);assert magic==b'glTF' and version==2 and length==len(b)
    n,typ=struct.unpack_from('<I4s',b,12);assert typ==b'JSON';doc=json.loads(b[20:20+n]);off=20+n;size,typ=struct.unpack_from('<I4s',b,off);assert typ==b'BIN\0';raw=b[off+8:off+8+size]
    def view(i):
        v=doc['bufferViews'][i];a=v.get('byteOffset',0);return raw[a:a+v['byteLength']]
    def acc(i):
        a=doc['accessors'][i];cols={'VEC3':3,'VEC2':2,'SCALAR':1}[a['type']];dt={5126:'<f4',5123:'<u2',5125:'<u4'}[a['componentType']];x=np.frombuffer(view(a['bufferView']),dt,count=a['count']*cols,offset=a.get('byteOffset',0));return x.reshape(-1,cols) if cols>1 else x
    materials=[]
    for m in doc['materials']:
        t=doc['textures'][m['pbrMetallicRoughness']['baseColorTexture']['index']];im=Image.open(io.BytesIO(view(doc['images'][t['source']]['bufferView']))).convert('RGBA');materials.append((np.array(im)/255.,m.get('alphaMode')=='MASK'))
    meshes=[]
    for m in doc['meshes']:
        p=m['primitives'][0];a=p['attributes'];meshes.append((acc(a['POSITION']),acc(a['NORMAL']),acc(a['TEXCOORD_0']),acc(p['indices']).reshape(-1,3),p['material']))
    return [(meshes[n['mesh']],np.asarray(n.get('translation',[0,0,0]))) for n in doc['nodes']],materials

def unit(a):return a/np.linalg.norm(a)
def linear(c):return np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4)
def srgb(c):return np.where(c<=.0031308,12.92*c,1.055*np.maximum(c,0)**(1/2.4)-.055)
def sample(tex,uv,mask):
    h,w=tex.shape[:2];u=uv[...,0]*w-.5;v=uv[...,1]*h-.5;x=np.floor(u).astype(int);y=np.floor(v).astype(int);fx=(u-x)[...,None];fy=(v-y)[...,None]
    def at(x,y):return tex[np.clip(y,0,h-1),np.clip(x,0,w-1)] if mask else tex[y%h,x%w]
    return (at(x,y)*(1-fx)+at(x+1,y)*fx)*(1-fy)+(at(x,y+1)*(1-fx)+at(x+1,y+1)*fx)*fy

def render(path,angle=0.,width=512,height=512,scene=False,elevation=.12):
    items,mats=read_glb(path);target=np.array([0,3.35,0]) if not scene else np.array([0,1.65,-1.2]);extent=8.6 if not scene else 12.4
    facing=unit(np.array([math.sin(angle),elevation,math.cos(angle)]));right=unit(np.cross([0.,1.,0.],facing));up=np.cross(facing,right);scale=height/extent
    zbuf=np.full((height,width),-np.inf);ids=np.zeros((height,width),np.uint8);rgb=np.full((height,width,3),[.72,.75,.72],dtype=float);light=unit(np.array([-.42,.84,.43]))
    for (p,n,uv,idx,mat),translation in items:
        tex,mask=mats[mat];pos=p+translation-target;xy=np.column_stack((width*.5+(pos@right)*scale,height*.5-(pos@up)*scale));z=pos@facing
        for tri in idx:
            a,b,c=xy[tri];lo=np.maximum(np.floor(np.min([a,b,c],axis=0)).astype(int),0);hi=np.minimum(np.ceil(np.max([a,b,c],axis=0)).astype(int),[width-1,height-1]);
            if np.any(lo>hi):continue
            d=b-a;e=c-a;den=d[0]*e[1]-d[1]*e[0]
            if abs(den)<1e-9:continue
            xx,yy=np.meshgrid(np.arange(lo[0],hi[0]+1)+.5,np.arange(lo[1],hi[1]+1)+.5);qx=xx-a[0];qy=yy-a[1];w1=(qx*e[1]-qy*e[0])/den;w2=(d[0]*qy-d[1]*qx)/den;w0=1-w1-w2
            w=np.stack((w0,w1,w2),axis=-1);zz=w@z[tri];ys=slice(lo[1],hi[1]+1);xs=slice(lo[0],hi[0]+1);old=zbuf[ys,xs];valid=(w.min(-1)>=-1e-7)&(zz>old)
            if not valid.any():continue
            weights=w[valid];rgba=sample(tex,weights@uv[tri],mask);keep=rgba[:,3]>=.5 if mask else np.ones(len(rgba),bool)
            if not keep.any():continue
            yy0,xx0=np.nonzero(valid);yy0=yy0[keep];xx0=xx0[keep];weights=weights[keep];norm=weights@n[tri];norm/=np.maximum(np.linalg.norm(norm,axis=1,keepdims=True),1e-12)
            if mask:norm=np.where((norm@facing<0)[:,None],-norm,norm)
            lambert=np.maximum(norm@light,0);col=srgb(linear(rgba[keep,:3])*(.57+.43*lambert[:,None]));rgb[ys,xs][yy0,xx0]=col;old[yy0,xx0]=zz[yy0,xx0];ids[ys,xs][yy0,xx0]=2 if mask else 1
    return Image.fromarray(np.clip(np.rint(rgb*255),0,255).astype('uint8')),ids

def main():
    ap=argparse.ArgumentParser();ap.add_argument('assets',type=Path);ap.add_argument('output',type=Path);ap.add_argument('--size',type=int,default=512);a=ap.parse_args();a.output.mkdir(parents=True,exist_ok=True);records=[];size=a.size
    sheet=Image.new('RGB',(size*3,(size+28)*2),'#f2f1ec');d=ImageDraw.Draw(sheet)
    for row,name in enumerate(('v5-control','v6')):
        for col,angle in enumerate((0,math.pi/3,2*math.pi/3)):
            im,ids=render(a.assets/f'{name}-tree.glb',angle,size,size);im.save(a.output/f'{name}-view{col}.png');Image.fromarray((ids==2).astype('uint8')*255).save(a.output/f'{name}-mask{col}.png');sheet.paste(im,(col*size,row*(size+28)));d.text((col*size+12,row*(size+28)+size+6),f'{name} | view {col+1} | {int((ids==2).sum())} foliage pixels',fill='#26302a');records.append(dict(mode=name,view=col,leaf_pixels=int((ids==2).sum()),visible_pixels=int((ids>0).sum()),total_pixels=ids.size))
    sheet.save(a.output/'tree-comparison.png');im,ids=render(a.assets/'v6-courtyard.glb',.63,size*2,size,True,.48);im.save(a.output/'courtyard-preview.png');(a.output/'cpu-metrics.json').write_text(json.dumps(records,indent=2)+'\n');print(json.dumps(records,indent=2))
if __name__=='__main__':main()
