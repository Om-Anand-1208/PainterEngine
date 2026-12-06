#!/usr/bin/env python3
"""Offline, experimental sRGB albedo stylizer. Requires Pillow and NumPy."""
import argparse, hashlib, json
from pathlib import Path
import numpy as np
from PIL import Image

Image.MAX_IMAGE_PIXELS = 16_777_216

def load(path, size, assume_srgb):
    with Image.open(path) as im:
        if im.width*im.height>Image.MAX_IMAGE_PIXELS or im.mode not in ('RGB','L'):
            raise ValueError('expected an opaque RGB or greyscale image up to 16 megapixels')
        if im.info.get('icc_profile') or (im.info.get('gamma') is not None and abs(im.info['gamma']-0.45455)>.001):
            raise ValueError('embedded ICC profile unsupported; convert explicitly to sRGB first')
        if not assume_srgb:
            raise ValueError('untagged input requires explicit --assume-srgb')
        return np.asarray(im.convert('RGB').resize((size,size),Image.Resampling.LANCZOS),dtype=np.float32)/255.0

def soften(a, step, sigma):
    total=a.copy(); weight=np.ones(a.shape[:2]+(1,),np.float32)
    for dy,dx in ((0,step),(0,-step),(step,0),(-step,0)):
        sample=np.roll(a,(dy,dx),(0,1)); diff=np.mean((sample-a)**2,axis=2,keepdims=True)
        w=np.exp(-diff/(sigma*sigma)); total+=w*sample;weight+=w
    return total/weight

def render(a, variant):
    if variant=='raw': return a
    smooth=soften(soften(a,1,.09),2,.10)
    coarse=soften(smooth,4,.12)
    # Albedo remains the main signal; quantization follows the smoothed structure.
    levels=18 if variant=='soft' else 12
    quant=np.round(coarse*levels)/levels
    strength=.27 if variant=='soft' else .43
    result=np.clip(a*.48+smooth*.22+quant*strength+coarse*(.30-strength),0,1)
    if variant=='fragmented':
        # Pair local samples along the tangent to the photographed luminance gradient.
        lum=coarse.mean(axis=2); gx=np.roll(lum,-1,1)-np.roll(lum,1,1); gy=np.roll(lum,-1,0)-np.roll(lum,1,0)
        horizontal=(np.abs(gy)>np.abs(gx))[...,None]
        along_x=(np.roll(coarse,2,1)+np.roll(coarse,-2,1))*.5
        along_y=(np.roll(coarse,2,0)+np.roll(coarse,-2,0))*.5
        result=np.clip(result*.78+np.where(horizontal,along_x,along_y)*.22,0,1)
    if variant=='moss':
        height=np.linspace(0,1,a.shape[0],dtype=np.float32)[:,None]
        shadow=np.clip((.43-coarse.mean(axis=2))*2.4,0,1)
        mask=(np.clip((height-.30)*1.3,0,.7)*shadow)[...,None]
        result=result*(1-mask*.32)+np.array([.14,.22,.095],np.float32)*mask*.32
    return np.clip(result,0,1)

def main():
    ap=argparse.ArgumentParser();ap.add_argument('input',type=Path);ap.add_argument('output',type=Path);ap.add_argument('--size',type=int,choices=(512,1024),default=512);ap.add_argument('--variant',choices=('raw','soft','fragmented','moss'),default='soft');ap.add_argument('--assume-srgb',action='store_true');args=ap.parse_args()
    if args.input.resolve()==args.output.resolve(): raise ValueError('input and output must differ')
    a=load(args.input,args.size,args.assume_srgb); out=(render(a,args.variant)*255+.5).astype(np.uint8)
    args.output.parent.mkdir(parents=True,exist_ok=True)
    Image.fromarray(out,'RGB').save(args.output,format='PNG',optimize=False,compress_level=9)
    edge=float((np.mean(np.abs(out[:,0].astype(float)-out[:,-1]))+np.mean(np.abs(out[0].astype(float)-out[-1])))/2)
    print(json.dumps({'input':str(args.input),'input_sha256':hashlib.sha256(args.input.read_bytes()).hexdigest(),'output':str(args.output),'output_sha256':hashlib.sha256(args.output.read_bytes()).hexdigest(),'size':args.size,'variant':args.variant,'profile':'explicitly assumed sRGB','periodic_filter':True,'edge_mismatch_rgb_mean':edge},sort_keys=True))
if __name__=='__main__':main()
