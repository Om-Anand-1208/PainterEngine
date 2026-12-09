#!/usr/bin/env python3
"""Downsample CC0 equirectangular sky and blend the horizontal seam in linear light."""
from pathlib import Path
import numpy as np
from PIL import Image
root=Path(__file__).resolve().parents[2]
src=root/'assets/research/m8c-r3/inputs/anime-day-cumulus-original.png';dst=root/'assets/research/m8c-r3/panorama.png'
with Image.open(src) as im:
 if im.size!=(4096,2048):raise ValueError('unexpected source panorama dimensions')
 srgb=np.asarray(im.convert('RGB').resize((2048,1024),Image.Resampling.LANCZOS),dtype=np.float32)/255
linear=np.where(srgb<=.04045,srgb/12.92,((srgb+.055)/1.055)**2.4)
width=32;left=linear[:,:width].copy();right=linear[:,-width:][:,::-1].copy()
t=(np.arange(width,dtype=np.float32)/(width-1))[None,:,None];mix=.5*(1-t)
linear[:,:width]=left*(1-mix)+right*mix
linear[:,-width:]=(right*(1-mix)+left*mix)[:,::-1]
srgb=np.where(linear<=.0031308,12.92*linear,1.055*np.maximum(linear,0)**(1/2.4)-.055)
Image.fromarray(np.round(np.clip(srgb,0,1)*255).astype('uint8'),'RGB').save(dst)
print('saved',dst.relative_to(root),'2:1, 32-pixel linear-light seam blend')
