"""Deterministic original material candidates; no external inputs. Pillow and NumPy."""
import math, random
import numpy as np
from PIL import Image, ImageDraw
from generate_m7b_refined import sprig as old

def v5_sprite(seed,i):
    # Reconstructed from the pinned V5 generator's sprite() function.
    if i<2: return old.sprite(seed,i)
    rng=random.Random(seed+i*1013);pal=old.PALETTES[i]
    im=Image.new('RGBA',(old.N*old.S,old.N*old.S),(*pal[0],0));d=ImageDraw.Draw(im);bend=18 if i==2 else -24
    def stem(t):return (128+bend*math.sin(math.pi*t*.75),232-190*t)
    d.line([old.pt(*stem(k/40)) for k in range(41)],fill=(105,103,55,255),width=3*old.S)
    for j in range(7):
        t=.16+j*.11;origin=stem(t);side=(-1 if j%2 else 1);angle=-math.pi/2+side*(.8 if i==2 else 1.15);length=30+7*(j%3)
        tip=(origin[0]+math.cos(angle)*length,origin[1]+math.sin(angle)*length)
        d.line([old.pt(*origin),old.pt(*tip)],fill=(102,105,52,255),width=2*old.S)
        for k in (.4,.75):
            base=(origin[0]+(tip[0]-origin[0])*k,origin[1]+(tip[1]-origin[1])*k)
            for sign in (-1,1):old.leaf(im,rng,base,angle+sign*.65,18+6*(1-t),5 if i==2 else 9,pal)
        old.leaf(im,rng,tip,angle,23,5 if i==2 else 10,pal)
    return old.dilate_rgb(im.resize((256,256),Image.Resampling.LANCZOS))

def sprite(seed,i):
    """Fuller branching sprays with small individually marked leaves, rooted at (.5,232/256)."""
    rng=random.Random(seed+7919*i);pal=[((57,100,48),(126,167,70),(198,190,104),(44,101,77)),((69,110,49),(147,178,84),(205,193,107),(51,111,81)),((54,99,65),(116,157,91),(186,186,111),(44,100,91)),((83,113,50),(163,181,80),(219,196,104),(62,113,73))][i]
    im=Image.new('RGBA',(768,768),(*pal[0],0));d=ImageDraw.Draw(im);bend=rng.uniform(-18,18)
    def stem(t):return (128+bend*math.sin(t*math.pi),232-184*t)
    d.line([old.pt(*stem(j/40)) for j in range(41)],fill=(111,103,58,255),width=3*old.S)
    # Alternate lateral branches in varied length and angle; leaves follow each twig.
    for j in range(7,-1,-1):
        t=.13+j*.102;start=stem(t)
        for side in (-1,1):
            reach=rng.uniform(55,80)*(1-.40*t);angle=-math.pi/2+side*rng.uniform(.82,1.42)
            tip=(start[0]+reach*math.cos(angle),start[1]+reach*math.sin(angle))
            d.line([old.pt(*start),old.pt(*tip)],fill=(101,107,56,255),width=2*old.S)
            for u in (.25,.53,.80):
                base=tuple(a+(b-a)*u for a,b in zip(start,tip))
                for sign in (-1,1):
                    old.leaf(im,rng,base,angle+sign*rng.uniform(.45,.95),rng.uniform(19,31)*(1-.16*t),rng.uniform(5.8,9.5),pal)
            old.leaf(im,rng,tip,angle,rng.uniform(20,29),8,pal)
    old.leaf(im,rng,stem(.86),-math.pi/2,26,8,pal)
    # Keep alpha gutter; crop any stray tips with an explicit smooth safety border.
    im=im.resize((256,256),Image.Resampling.LANCZOS);a=np.array(im);a[:5,:,3]=a[-5:,:,3]=a[:,:5,3]=a[:,-5:,3]=0
    return old.dilate_rgb(Image.fromarray(a))

def periodic_noise(seed,n,grid):
    """Periodic bilinear field (no discontinuity introduced at the repeat boundary)."""
    rng=np.random.default_rng(seed);a=rng.random((grid,grid));p=np.arange(n)*grid/n;i=p.astype(int);t=p-i;t=t*t*(3-2*t);j=(i+1)%grid
    x=a[:,i]*(1-t)+a[:,j]*t
    return x[i,:]*(1-t[:,None])+x[j,:]*t[:,None]

def stone(seed,n=512):
    """Layered mineral grain and strata. Original albedo, not baked scene lighting."""
    y,x=np.mgrid[0:n,0:n]/n;coarse=periodic_noise(seed,n,5);fine=periodic_noise(seed+1,n,83);grain=periodic_noise(seed+2,n,137);warp=periodic_noise(seed+3,n,9)
    phase=2*math.pi*(y*9+.23*np.sin(2*math.pi*x*2)+.40*(warp-.5));strata=np.sin(phase)
    # restrained hairline fissures in a warped periodic mineral field
    vein=np.exp(-((np.sin(2*math.pi*(y*3+x*2+.40*warp)))/.033)**2)*(coarse>.51)
    value=16*(coarse-.5)+13*(fine-.5)+9*(grain-.5)+4*strata-13*vein
    base=np.array([183,173,151]);rgb=base+value[...,None]*np.array([1,.95,.76])+((warp-.5)*5)[...,None]*np.array([1,-.15,-1])
    return Image.fromarray(np.clip(rgb,0,255).astype('uint8'))

def bark(seed,n=512):
    y,x=np.mgrid[0:n,0:n]/n;warp=periodic_noise(seed,n,7);fine=periodic_noise(seed+2,n,96);broad=periodic_noise(seed+3,n,9)
    p=2*math.pi*(x*18+.38*warp+.15*np.sin(2*math.pi*y*2));ridges=np.sin(p)+.37*np.sin(2*p+.2)
    fissure=np.maximum(0,-ridges)**5
    broken=np.maximum(0,np.sin(2*math.pi*(y*13+.8*warp))-.76)*np.maximum(0,-ridges+.25)
    v=13*ridges-15*fissure-11*broken+20*(broad-.5)+12*(fine-.5)
    rgb=np.array([136,107,79])+v[...,None]*np.array([1,.86,.67]);return Image.fromarray(np.clip(rgb,0,255).astype('uint8'))

def moss(seed):
    n=256;y,x=np.mgrid[0:n,0:n];r=np.random.default_rng(seed);noise=periodic_noise(seed,n,13);shape=((x-127.5)/119)**2+((y-127.5)/103)**2
    alpha=np.clip((.90-shape+(noise-.5)*.6)*255*7,0,255);fine=periodic_noise(seed+1,n,89);a=np.empty((n,n,4),np.uint8);a[:,:,:3]=np.clip(np.array([89,120,49])+((fine-.5)*48+(noise-.5)*33)[...,None]*np.array([1,.9,.55]),0,255);a[:,:,3]=alpha.astype(np.uint8)
    return old.dilate_rgb(Image.fromarray(a))
