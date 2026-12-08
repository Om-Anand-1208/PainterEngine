#!/usr/bin/env python3
"""Original, deliberately designed carved-stone material study. No reference pixels.
Optional input is a separately licensed/approved diffuse texture, not a screenshot.
Output baked base colour for current renderer, plus height for authoring only.
No runtime normal-map dependency. Fixed micro-relief highlights are optional.
"""
import argparse, hashlib, json, math
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

def smooth(a,b,x):
    t=np.clip((x-a)/(b-a),0,1); return t*t*(3-2*t)

def field(rng,n,grid):
    a=Image.fromarray(np.uint8(rng.uniform(0,255,(grid,grid))))
    return np.asarray(a.resize((n,n),Image.Resampling.BICUBIC),dtype=np.float32)/255-.5

def relief(n):
    y,x=np.mgrid[:n,:n].astype(np.float32); x=(x+.5)/n*2-1; y=(y+.5)/n*2-1
    r=np.hypot(x,y); t=np.arctan2(y,x)
    def band(c,w): return np.exp(-((r-c)/w)**2)
    h=.18+.16*band(.70,.016)+.18*band(.64,.012)+.12*band(.49,.015)+.11*band(.36,.014)
    # Original sun wheel: tapered rays; alternate relief ridges and deep grooves.
    ray=np.abs(np.sin(8*t)); inside=smooth(.14,.19,r)*(1-smooth(.50,.58,r))
    h+=.28*inside*(1-smooth(.10,.32,ray))
    h+=.25*(1-smooth(.14,.17,r))+.10*band(.19,.015)
    # Repeating carved petals in annular frieze, with a deliberately distinct design.
    h+=.12*band(.57,.035)*(.5+.5*np.cos(24*t))**3
    # Square panel frame and diagonal leaf/lozenge ornament on four corners.
    q=np.maximum(np.abs(x),np.abs(y)); h+=.18*np.exp(-((q-.89)/.018)**2)+.11*np.exp(-((q-.80)/.014)**2)
    for sx in (-1,1):
        for sy in (-1,1):
            dx=x-sx*.72;dy=y-sy*.72;loz=np.abs(dx)+np.abs(dy)
            h+=.12*np.exp(-((loz-.075)/.014)**2)
    return h.astype(np.float32)

def base_stone(n,seed,source=None):
    rng=np.random.default_rng(seed); y,x=np.mgrid[:n,:n].astype(np.float32)
    coarse=field(rng,n,9); strata=np.sin(y/n*math.tau*12+2*field(rng,n,7)); grain=field(rng,n,85)
    base=np.array([218,181,133],np.float32)+((coarse*20+strata*3+grain*11)[...,None])*np.array([1,.92,.76])
    if source:
        with Image.open(source) as im:
            if im.width*im.height>32_000_000: raise ValueError('source texture too large')
            im=im.convert('RGB').resize((n,n),Image.Resampling.LANCZOS)
            src=np.asarray(im,dtype=np.float32); lum=src@np.array([.2126,.7152,.0722]); lo,hi=np.percentile(lum,[5,95]);
            if hi-lo<1: raise ValueError('source has no useful variation')
            # Retain structure, re-palette without treating source photo as target art.
            base+=np.clip((lum-(lo+hi)/2)/(hi-lo),-.7,.7)[...,None]*np.array([34,31,25])
    im=Image.fromarray(np.clip(base,0,255).astype('uint8'));d=ImageDraw.Draw(im)
    # Short directional mineral marks and chipped grains, not unrelated colour blobs.
    for i in range(n*n//150):
        px,py=map(int,rng.integers(2,n-5,2));v=int(rng.integers(-20,19));b=np.asarray(im.getpixel((px,py)),int)
        c=tuple(map(int,np.clip(b+v,0,255))); w=int(rng.integers(1,max(3,n//145)))
        d.line((px,py,px+w,py+int(rng.integers(-1,2))),fill=c,width=1)
    return np.asarray(im,dtype=np.float32),rng

def build(out,n=1024,seed=812,source=None):
    if n not in (256,512,1024,2048): raise ValueError('choose power of two 256..2048')
    out.mkdir(parents=True,exist_ok=True);base,rng=base_stone(n,seed,source);h=relief(n)
    # Damage is coherent and rare: a few thin cracks, not everywhere.
    cracks=Image.new('L',(n,n));draw=ImageDraw.Draw(cracks)
    for a,b in [((.05,.28),(.29,.42)),((.72,.01),(.61,.24)),((.92,.73),(.81,.58)),((.08,.93),(.28,.79))]:
        pts=[]
        for i in range(9):
            t=i/8;p=(1-t)*np.array(a)+t*np.array(b)+rng.uniform(-.014,.014,2);pts.append(tuple(p*n))
        draw.line(pts,fill=220,width=max(1,n//420))
    crack=np.asarray(cracks.filter(ImageFilter.GaussianBlur(n/1600)),dtype=np.float32)/255
    h=np.clip(h-crack*.12,0,1)
    dy,dx=np.gradient(h);slope=np.clip((-dx-dy)*n*.17,-1,1)
    # AO-like cavity emphasis plus bounded, subtle directional microrelief candidate.
    blur=np.asarray(Image.fromarray(np.uint8(h*255)).filter(ImageFilter.GaussianBlur(n/95)),np.float32)/255
    cavity=np.clip((blur-h)*3,0,.6)
    neutral=base*(1-.24*cavity[...,None])-crack[...,None]*np.array([25,27,25])
    accent=neutral+slope[...,None]*np.array([17,15,10])
    for name,a in [('stone',base),('relief-neutral',neutral),('relief-micro',accent)]:
        Image.fromarray(np.clip(a,0,255).astype('uint8')).save(out/(name+'.png'))
    Image.fromarray(np.uint16(h*65535)).save(out/'relief-height-authoring.png')
    record={'seed':seed,'size':n,'source_sha256':hashlib.sha256(Path(source).read_bytes()).hexdigest() if source else None,'source_note':'Caller must independently verify source license and record provenance; none is bundled.','files':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in sorted(out.glob('*.png'))}}
    (out/'materials.json').write_text(json.dumps(record,indent=2)+'\n');return record
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);p.add_argument('--size',type=int,default=1024);p.add_argument('--seed',type=int,default=812);p.add_argument('--source',type=Path);a=p.parse_args();print(json.dumps(build(a.output,a.size,a.seed,a.source),indent=2))
