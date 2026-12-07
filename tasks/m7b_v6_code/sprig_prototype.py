#!/usr/bin/env python3
"""Original deterministic foliage sprite prototype; Pillow + NumPy, no external images.
Outputs four independent 256x256 RGBA sprites (not a packed runtime atlas).
The checkerboard sheet is a preview only. Not a production or art-approved asset.
"""
import argparse, hashlib, math, random
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw
S=3
N=256
PALETTES=[((72,113,57),(145,175,79),(207,195,113),(55,104,78)),((65,110,71),(132,166,86),(190,193,104),(45,103,91)),((78,119,45),(151,178,72),(208,190,95),(66,120,86)),((66,101,70),(125,159,100),(181,185,111),(46,94,86))]
def lerp(a,b,t):return tuple(round(x+(y-x)*t) for x,y in zip(a,b))
def pt(x,y):return (round(x*S),round(y*S))
def leaf(canvas,rng,origin,angle,length,width,palette):
    dx,dy=math.cos(angle),math.sin(angle); nx,ny=-dy,dx; curve=rng.uniform(-.18,.18)*length
    def p(t,w):
        off=curve*math.sin(math.pi*t)+w
        return (origin[0]+dx*t*length+nx*off,origin[1]+dy*t*length+ny*off)
    def half(t):return width*(math.sin(math.pi*t)**.75)*(1+.12*math.sin(t*math.pi*3))
    points=[p(0,0)]; asym=rng.uniform(.76,1.24)
    for i in range(1,25):
        t=i/25;points.append(p(t,half(t)*(1+rng.uniform(-.09,.09))))
    points.append(p(1,0))
    for i in range(24,0,-1):
        t=i/25;points.append(p(t,-half(t)*asym*(1+rng.uniform(-.09,.09))))
    mask=Image.new('L',canvas.size);ImageDraw.Draw(mask).polygon([pt(*q) for q in points],fill=255)
    rgb=Image.new('RGB',canvas.size,lerp(palette[0],palette[1],rng.uniform(.2,.65)));d=ImageDraw.Draw(rgb)
    # Broad tones track the centreline; the small marks follow the blade.
    for side in [-1,1]:
        c=lerp(palette[3],palette[1],rng.uniform(.2,.85))
        outline=[p(i/20,0) for i in range(21)]+[p(i/20,side*half(i/20)*(asym if side<0 else 1)) for i in range(20,-1,-1)]
        d.polygon([pt(*q) for q in outline],fill=c)
    for _ in range(55):
        t=rng.uniform(.08,.94); w=rng.uniform(-.85,.85)*half(t); dl=rng.uniform(.035,.15); ww=rng.uniform(.5,2.2)
        color=lerp(rng.choice([palette[0],palette[3]]),rng.choice([palette[1],palette[2]]),rng.uniform(.32,.95))
        # tapered strokes follow the longitudinal axis, with a mild outward slant
        t2=min(.99,t+dl);w2=w*1.12
        d.polygon([pt(*p(t,w-ww)),pt(*p(t,w+ww)),pt(*p(t2,w2+ww*.4)),pt(*p(t2,w2-ww*.3))],fill=color)
    vein=lerp(palette[1],palette[2],.35)
    d.line([pt(*p(i/24,0)) for i in range(24)],fill=vein,width=max(1,round(.5*S)))
    for t in (.22,.38,.54,.70,.83):
        for side in (-1,1):
            tt=min(.96,t+.14); d.line([pt(*p(t,0)),pt(*p(tt,side*half(tt)*.65))],fill=lerp(vein,palette[0],.45),width=S)
    rgba=rgb.convert('RGBA');rgba.putalpha(mask);canvas.alpha_composite(rgba)
def dilate_rgb(im,steps=14):
    # Fill only zero-alpha RGB from nearby colored pixels; alpha is unchanged.
    arr=np.array(im);known=arr[:,:,3]>0
    rgb=arr[:,:,:3].copy()
    for _ in range(steps):
        prev=known.copy(); pad=np.pad(prev,1,constant_values=False); col=np.pad(rgb,((1,1),(1,1),(0,0)),mode='edge')
        for dy,dx in ((0,-1),(0,1),(-1,0),(1,0),(-1,-1),(-1,1),(1,-1),(1,1)):
            source=pad[1+dy:1+dy+N,1+dx:1+dx+N]; use=(~known)&source
            rgb[use]=col[1+dy:1+dy+N,1+dx:1+dx+N][use];known|=use
        if known.all():break
    arr[:,:,:3]=rgb
    return Image.fromarray(arr)
def sprite(seed,index):
    rng=random.Random(seed+index*1009);palette=PALETTES[index];im=Image.new('RGBA',(N*S,N*S),(*palette[0],0));draw=ImageDraw.Draw(im)
    bend=rng.uniform(-25,25)
    def stem(t):return (128+bend*math.sin(t*math.pi*.75),232-186*t)
    draw.line([pt(*stem(i/40)) for i in range(41)],fill=(96,101,48,255),width=3*S)
    # Build the twig from the top down; bottom leaves are layered in front.
    for j in range(8,-1,-1):
        t=.12+j*.092; x,y=stem(t); side=-1 if j%2==0 else 1
        for s in (side,-side):
            angle=(-math.pi/2)+s*rng.uniform(.56,1.13);length=rng.uniform(45,68)*(1-.38*t);w=rng.uniform(10,16)*(1-.32*t)
            attach=(x,y+(0 if s==side else 4));leaf(im,rng,attach,angle,length,w,palette)
    leaf(im,rng,stem(.88),-math.pi/2+rng.uniform(-.17,.17),38,11,palette)
    # Pillow RGBA resampling uses a premultiplied-alpha conversion. Dilation adds transparent RGB afterward.
    im=im.resize((N,N),Image.Resampling.LANCZOS);im=dilate_rgb(im)
    alpha=np.array(im)[:,:,3];assert not (alpha[:6].any() or alpha[-6:].any() or alpha[:,:6].any() or alpha[:,-6:].any()),'sprite touches safety gutter'
    return im

def save(im,path):
    import io
    b=io.BytesIO();im.save(b,format='PNG',compress_level=9);data=b.getvalue()
    if path.exists() and path.read_bytes()!=data:raise FileExistsError(f'refusing overwrite: {path}')
    path.write_bytes(data);print(path.name,hashlib.sha256(data).hexdigest())

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--seed',type=int,default=817);ap.add_argument('--output',type=Path,required=True);a=ap.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    sheet=Image.new('RGB',(N*2,N*2));d=ImageDraw.Draw(sheet)
    for y in range(0,N*2,16):
        for x in range(0,N*2,16):d.rectangle((x,y,x+15,y+15),fill=(191,191,191) if (x//16+y//16)%2 else (222,222,222))
    for i in range(4):
        im=sprite(a.seed,i);save(im,a.output/f'sprig-{i}.png');sheet.paste(im,(i%2*N,i//2*N),im)
        alpha=np.array(im)[:,:,3];print('coverage',i,int((alpha>=128).sum()),alpha.size)
    save(sheet,a.output/'sprig-preview.png')
if __name__=='__main__':main()
