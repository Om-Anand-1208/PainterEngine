#!/usr/bin/env python3
"""Prepare review water studies for bounded sRGB GPU sampling.

Source studies are AI-generated; this does not create transparent water or
prove animation quality. Opposing borders are blended in linear light.
"""
from pathlib import Path
import numpy as np
from PIL import Image
root=Path(__file__).resolve().parents[2]
src=root/'assets/research/m8c-r4/water-options';out=root/'assets/demo/m8c-r4/water';out.mkdir(parents=True,exist_ok=True)
for style,name in [('clear','a-clear-turquoise.png'),('jade','b-painterly-jade.png'),('bright','c-anime-highlights.png')]:
 with Image.open(src/name) as im:
  rgb=np.asarray(im.convert('RGB').resize((1024,1024),Image.Resampling.LANCZOS),dtype=np.float32)/255
 linear=np.where(rgb<=.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
 n=48; t=(np.arange(n,dtype=np.float32)/(n-1)).reshape(1,n,1);mix=.5*(1-t)
 left=linear[:,:n].copy();right=linear[:,-n:][:,::-1].copy()
 linear[:,:n]=left*(1-mix)+right*mix;linear[:,-n:]=(right*(1-mix)+left*mix)[:,::-1]
 top=linear[:n,:,:].copy();bottom=linear[-n:,:,:][::-1].copy();v=mix.transpose(1,0,2)
 linear[:n,:,:]=top*(1-v)+bottom*v;linear[-n:,:,:]=(bottom*(1-v)+top*v)[::-1]
 rgb=np.where(linear<=.0031308,12.92*linear,1.055*np.maximum(linear,0)**(1/2.4)-.055)
 Image.fromarray(np.round(np.clip(rgb,0,1)*255).astype('uint8'),'RGB').save(out/(style+'.png'))
 print('Prepared',style)
