#!/usr/bin/env python3
"""Perspective CPU preview of actual GLB triangles, base bilinear alpha/depth, sky/fog.
No Vulkan, no shadows/mips, no backface culling; comparison only.
"""
import argparse, math
from pathlib import Path
import numpy as np
from PIL import Image
from cpu_preview import read_glb, sample, linear, srgb, unit
HORIZON=np.array([.38,.48,.54]);ZENITH=np.array([.12,.32,.52]);SUN=np.array([1.,.78,.43]);LIGHT=unit(np.array([-.5,.85,.45]))
def sky(ray):
    return HORIZON+(ZENITH-HORIZON)*np.sqrt(np.clip(ray[...,1:2],0,1))
def fog(lit,world,eye):
    delta=world-eye;distance=np.linalg.norm(delta,axis=-1,keepdims=True);ray=delta/np.maximum(distance,1e-12)
    t=np.exp(-.035*np.maximum(0,distance-5.));return sky(ray)*(1-t)+lit*t

def clip_triangle(v,near=.25):
    out=[]
    for a,b in zip(v,np.roll(v,-1,axis=0)):
        inside=a[2]>=near;next_in=b[2]>=near
        if inside:out.append(a)
        if inside!=next_in:out.append(a+(b-a)*((near-a[2])/(b[2]-a[2])))
    return [np.array([out[0],out[i],out[i+1]]) for i in range(1,len(out)-1)]

def render(path,enabled,width=640,height=360):
    items,mats=read_glb(path);eye=np.array([.3,2.2,9.4]);forward=unit(np.array([0.,1.7,-4.])-eye);right=unit(np.cross(forward,[0,1,0]));up=np.cross(right,forward);basis=np.stack((right,up,forward),axis=1)
    f=height/(2*math.tan(math.radians(26)));yy,xx=np.mgrid[:height,:width];ray=forward+((xx+.5-width/2)/f)[...,None]*right-((yy+.5-height/2)/f)[...,None]*up;ray/=np.linalg.norm(ray,axis=-1,keepdims=True)
    if enabled:
        dot=np.maximum(0,ray@LIGHT);u=np.clip((dot-.9992)/.0006,0,1);rgb=np.clip(sky(ray)+(.28*(dot**32*.30+u*u*(3-2*u)))[...,None]*SUN,0,1)
    else:rgb=np.broadcast_to(np.array([.052,.079,.106]),(height,width,3)).copy()
    zbuf=np.full((height,width),np.inf);count=0
    for (pos,n,uv,idx,mat),translation in items:
        world=pos+translation;camera=(world-eye)@basis;v=np.concatenate((camera,world,n,uv),axis=1);tex,mask=mats[mat]
        for face in idx:
            tri=v[face]
            if np.all(tri[:,2]<.25):continue
            for t in [tri] if np.all(tri[:,2]>=.25) else clip_triangle(tri):
                z=t[:,2];xy=np.column_stack((width/2+f*t[:,0]/z,height/2-f*t[:,1]/z));a,b,c=xy
                lo=np.maximum(np.floor(xy.min(0)).astype(int),0);hi=np.minimum(np.ceil(xy.max(0)).astype(int),[width-1,height-1]);
                if np.any(lo>hi):continue
                d=b-a;e=c-a;den=d[0]*e[1]-d[1]*e[0]
                if abs(den)<1e-10:continue
                qx=xx[lo[1]:hi[1]+1,lo[0]:hi[0]+1]+.5-a[0];qy=yy[lo[1]:hi[1]+1,lo[0]:hi[0]+1]+.5-a[1];w1=(qx*e[1]-qy*e[0])/den;w2=(d[0]*qy-d[1]*qx)/den;w=np.stack((1-w1-w2,w1,w2),axis=-1);weights=w/z;inv=weights.sum(-1);zz=np.divide(1,inv,out=np.full_like(inv,np.inf),where=inv>0);ys=slice(lo[1],hi[1]+1);xs=slice(lo[0],hi[0]+1);old=zbuf[ys,xs];valid=(w.min(-1)>=-1e-8)&(zz<old)&(zz<=120)
                if not valid.any():continue
                weights=weights[valid]/inv[valid,None];p=weights@t[:,3:6];normal=weights@t[:,6:9];normal/=np.maximum(np.linalg.norm(normal,axis=1,keepdims=True),1e-12);rgba=sample(tex,weights@t[:,9:11],mask);keep=rgba[:,3]>=.5 if mask else np.ones(len(rgba),bool)
                if not keep.any():continue
                if mask:normal=np.where((np.sum(normal*(eye-p),axis=1)<0)[:,None],-normal,normal)
                lit=linear(rgba[:,:3])*(np.array([.10,.20,.30])+np.maximum(normal@LIGHT,0)[:,None]*np.array([.60,.40,.20]));col=fog(lit,p,eye) if enabled else lit
                yi,xi=np.nonzero(valid);yi=yi[keep];xi=xi[keep];rgb[ys,xs][yi,xi]=col[keep];old[yi,xi]=zz[valid][keep];count+=len(yi)
    print('atmosphere',enabled,'fragment updates',count,'visible pixels',int(np.isfinite(zbuf).sum()));return Image.fromarray(np.clip(np.rint(srgb(rgb)*255),0,255).astype('uint8'))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('asset',type=Path);p.add_argument('output',type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    for flag in (False,True):render(a.asset,flag).save(a.output/('environment.png' if flag else 'flat-background.png'))
    a0=Image.open(a.output/'flat-background.png');a1=Image.open(a.output/'environment.png');im=Image.new('RGB',(a0.width,a0.height*2));im.paste(a0,(0,0));im.paste(a1,(0,a0.height));im.save(a.output/'comparison.png')
