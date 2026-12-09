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
    t=np.exp(-.006*np.maximum(0,distance-8.));return sky(ray)*(1-t)+lit*t

def clip_triangle(v,near=.25):
    out=[]
    for a,b in zip(v,np.roll(v,-1,axis=0)):
        inside=a[2]>=near;next_in=b[2]>=near
        if inside:out.append(a)
        if inside!=next_in:out.append(a+(b-a)*((near-a[2])/(b[2]-a[2])))
    return [np.array([out[0],out[i],out[i+1]]) for i in range(1,len(out)-1)]

def smooth(a,b,x):
    t=np.clip((x-a)/(b-a),0,1);return t*t*(3-2*t)
def hash2(p):
    q=np.mod(p[..., [0,1,0]]*.1031,1);q=q+np.sum(q*(q[..., [1,2,0]]+33.33),axis=-1,keepdims=True);return np.mod((q[...,0]+q[...,1])*q[...,2],1)
def noise(p):
    i=np.floor(p);f=p-i;f=f*f*(3-2*f)
    return (hash2(i)*(1-f[...,0])+hash2(i+[1,0])*f[...,0])*(1-f[...,1])+(hash2(i+[0,1])*(1-f[...,0])+hash2(i+[1,1])*f[...,0])*f[...,1]
def clouds(rgb,ray,phase):
    p=ray[...,[0,2]]/np.maximum(ray[...,1:2]+.35,.03)*2.8+np.array([np.cos(phase),np.sin(phase)])*.15
    n=.7*noise(p)+.3*noise(p*2.4+[13,7]);shape=smooth(.49,.66,n)*smooth(.03,.18,ray[...,1]);c=np.array([.54,.65,.79])+smooth(.54,.74,n)[...,None]*np.array([.44,.32,.13]);return rgb*(1-shape[...,None])+c*shape[...,None]
def water(base,normal,p,eye,phase):
    v=eye-p;v/=np.maximum(np.linalg.norm(v,axis=1,keepdims=True),1e-8);a=5*p[:,0]+3*p[:,2]+12*phase;b=-2*p[:,0]+7*p[:,2]-7*phase
    wn=np.stack((.045*np.cos(a)+.025*np.cos(b),np.ones(len(a)),.028*np.cos(a)+.075*np.cos(b)),axis=1);wn/=np.linalg.norm(wn,axis=1,keepdims=True);nv=np.sum(wn*v,axis=1);f=.04+.96*(1-np.clip(nv,0,1))**5;refl=2*nv[:,None]*wn-v
    body=base*(np.array([.24,.32,.43])+np.maximum(normal@LIGHT,0)[:,None]*np.array([.72,.60,.40]));body=np.clip(body*(1+.08*(np.sin(a)+np.sin(b)))[:,None],0,1);h=v+LIGHT;h/=np.maximum(np.linalg.norm(h,axis=1,keepdims=True),1e-8);g=smooth(.965,.998,np.maximum(np.sum(wn*h,axis=1),0));return np.clip(body*(1-f[:,None]*.72)+sky(refl)*f[:,None]*.72+SUN*g[:,None]*.18,0,1)
def render(path,enabled,width=800,height=450,phase=0.,eye_pos=(0,1.65,11.5),target_pos=(0,4,-9),water_mat=-1):
    global HORIZON,ZENITH
    HORIZON=np.array([.62,.75,.87]) if enabled else np.array([.38,.48,.54]);ZENITH=np.array([.06,.27,.64]) if enabled else np.array([.12,.32,.52])
    items,mats=read_glb(path);eye=np.array(eye_pos,dtype=float);forward=unit(np.array(target_pos,dtype=float)-eye);right=unit(np.cross(forward,[0,1,0]));up=np.cross(right,forward);basis=np.stack((right,up,forward),axis=1)
    f=height/(2*math.tan(math.radians(26)));yy,xx=np.mgrid[:height,:width];ray=forward+((xx+.5-width/2)/f)[...,None]*right-((yy+.5-height/2)/f)[...,None]*up;ray/=np.linalg.norm(ray,axis=-1,keepdims=True)
    if enabled:
        dot=np.maximum(0,ray@LIGHT);u=np.clip((dot-.9992)/.0006,0,1);rgb=np.clip(sky(ray)+(.28*(dot**32*.30+u*u*(3-2*u)))[...,None]*SUN,0,1)
        rgb=clouds(rgb,ray,phase)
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
                lit=linear(rgba[:,:3])*(np.array([.24,.32,.43] if enabled else [.10,.20,.30])+np.maximum(normal@LIGHT,0)[:,None]*np.array([.72,.60,.40] if enabled else [.60,.40,.20]));
                if enabled and mat==water_mat:lit=water(linear(rgba[:,:3]),normal,p,eye,phase)
                col=fog(lit,p,eye) if enabled else lit
                yi,xi=np.nonzero(valid);yi=yi[keep];xi=xi[keep];rgb[ys,xs][yi,xi]=col[keep];old[yi,xi]=zz[valid][keep];count+=len(yi)
    print('atmosphere',enabled,'fragment updates',count,'visible pixels',int(np.isfinite(zbuf).sum()));return Image.fromarray(np.clip(np.rint(srgb(rgb)*255),0,255).astype('uint8'))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('asset',type=Path);p.add_argument('output',type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    for flag,phase,name in [(False,0.,'control'),(True,0.,'anime-daylight'),(True,.2,'anime-daylight-later')]:render(a.asset,flag,phase=phase).save(a.output/(name+'.png'))
    im=Image.new('RGB',(800,900));im.paste(Image.open(a.output/'control.png'),(0,0));im.paste(Image.open(a.output/'anime-daylight.png'),(0,450));im.save(a.output/'comparison.png')
