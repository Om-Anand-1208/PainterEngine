"""Offline candidate: shared indexed leaf surface, continuous UV and smooth normals.
Adapter compatible with m8cr5_art_refine.leaf's signature. No runtime changes.
"""
import math
import numpy as np
from PIL import Image
from mesh_v6 import Geometry, write_glb

def leaf(g,origin,angle,L,W,lift,arch,segments=6):
    if segments<3 or L<=0 or W<=0: raise ValueError("bad leaf dimensions")
    O=np.asarray(origin,float)
    if not np.isfinite([*O,angle,L,W,lift,arch]).all(): raise ValueError("nonfinite leaf")
    d=np.array([math.cos(angle),0,math.sin(angle)])
    s=np.array([-d[2],0,d[0]])
    def point(t,u):
        w=W*(.035+.965*math.sin(math.pi*t)**.85)
        return O+d*L*t+s*(u*w)+np.array([0,lift*t+arch*math.sin(math.pi*t)-.25*w*u*u,0])
    # Three rows across the width; keep longitudinal segmentation and smooth normals.
    across=2; start=len(g.pos); local=[]; tri=[]
    for i in range(segments+1):
        t=i/segments
        for j in range(across+1):
            u=2*j/across-1
            local.append(point(t,u));g.uv.append((j/across,1-t))
    for i in range(segments):
        for j in range(across):
            a=i*(across+1)+j;b=a+across+1
            tri.extend(((a,b+1,b),(a,a+1,b+1)))
    normals=np.zeros_like(local,dtype=float)
    for a,b,c in tri:
        n=np.cross(local[b]-local[a],local[c]-local[a])
        if np.linalg.norm(n)<1e-10:raise ValueError("degenerate leaf")
        for k in (a,b,c):normals[k]+=n
    normals/=np.linalg.norm(normals,axis=1)[:,None]
    g.pos.extend(map(tuple,local));g.norm.extend(map(tuple,normals))
    g.idx.extend(start+k for t in tri for k in t)

def painted_texture(kind="broadleaf",size=512):
    """Original art control: shaped colour bands and vein accents, not a photo filter.
    Texture entirely opaque, leaf shape comes from geometry, not alpha cutouts.
    """
    if kind not in ('broadleaf','fern','flower'):raise ValueError(kind)
    v,u=np.mgrid[0:size,0:size]/(size-1); t=1-v; x=2*u-1
    if kind=="flower":
        dark=np.array([93,37,99]);light=np.array([234,157,224])
        band=np.clip(.20+.65*t+.18*np.cos(x*2.5)+.07*np.sin(8*t+3*x),0,1)
        rgb=dark+(light-dark)*band[:,:,None]
        throat=np.exp(-((t-.07)/.12)**2-(x/.6)**2)
        rgb=rgb*(1-.65*throat[:,:,None])+np.array([244,193,65])*.65*throat[:,:,None]
    else:
        dark=np.array([25,82,43] if kind=="broadleaf" else [22,76,49])
        light=np.array([178,211,65] if kind=="broadleaf" else [131,191,74])
        # Wide asymmetric hue patches and a restrained secondary brush pattern.
        wave=np.sin(13*t+2.7*x+.75*np.sin(5*x))
        band=np.clip(.48+.18*wave+.15*np.cos(4*t-3*x)+.11*t-.18*np.abs(x)**2,0,1)
        band=np.round(band*12)/12
        rgb=dark+(light-dark)*band[:,:,None]
        for i in range(1,7):
            y=i/8
            curve=y+.13*np.abs(x)+.038*x*x
            a=np.exp(-((t-curve)/(.006+.005*(1-np.abs(x))))**2)*(.8-.5*np.abs(x))
            rgb=rgb*(1-.52*a[:,:,None])+np.array([207,221,98])*.52*a[:,:,None]
            a=np.exp(-((t-curve-.015)/.012)**2)*(.5-.3*np.abs(x))
            rgb=rgb*(1-.2*a[:,:,None])+dark*.2*a[:,:,None]
        vein=np.exp(-(x/.029)**2)*(.72-.25*t)
        rgb=rgb*(1-vein[:,:,None])+np.array([218,225,112])*vein[:,:,None]
        # Small interrupted highlight strokes, deterministic broad markings.
        for cx,cy,w,h in [(-.46,.31,.12,.029),(.34,.46,.14,.023),(-.22,.70,.08,.022),(.53,.76,.11,.018)]:
            a=np.maximum(0,1-((x-cx)/w)**2-((t-cy+.12*(x-cx))/h)**2)*.23
            rgb=rgb*(1-a[:,:,None])+light*a[:,:,None]
    return Image.fromarray(np.uint8(np.clip(rgb,0,255)),'RGB').convert('RGBA')

def generate(out):
    out.mkdir(parents=True,exist_ok=True);meshes={};mats={}
    for i,kind in enumerate(('broadleaf','fern','flower')):
        g=Geometry()
        for j in range(5):
            leaf(g,(i*2.4,0,0),j*math.tau/5,.9 if i==0 else .55 if i==1 else .27,.19 if i==0 else .085 if i==1 else .09,.55 if i<2 else .09,.16 if i<2 else .06,8)
        im=painted_texture(kind);im.save(out/(kind+'.png'))
        meshes[kind]=(g,kind);mats[kind]=(im,True)
    raw=write_glb(meshes,[(n,n,(0,0,0)) for n in meshes],mats)
    (out/'leaf-controls.glb').write_bytes(raw)
    return {k:{'triangles':len(v[0].idx)//3,'vertices':len(v[0].pos)} for k,v in meshes.items()}
if __name__=='__main__':
    import argparse,json
    p=argparse.ArgumentParser();p.add_argument('--output',type=__import__('pathlib').Path,required=True)
    print(json.dumps(generate(p.parse_args().output),indent=2))
