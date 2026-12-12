#!/usr/bin/env python3
"""Author an R5-only lakebank atlas from the existing baked ground.

No geometry, collision, water or historical scene is changed. The atlas is
embedded in a new GLB image view so the original base image stays intact.
"""
import io
import re
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tasks/m8c_r5_code'))
from bake_terrain import read_glb, write_glb, append_view, weights

def atlas():
    original=Image.open(ROOT/'assets/demo/m8c-r5/jungle-lake-r5.terrain.png').convert('RGB')
    size=original.width
    if original.size!=(1024,1024):raise ValueError('unexpected historical terrain atlas')
    src=np.asarray(original,dtype=np.float32)
    axis=((np.arange(size,dtype=np.float32)+.5)/size)*38-19
    x,z=np.meshgrid(axis,axis)
    angle=np.arctan2(z/6.6,x/8)
    r=np.hypot(x/8,z/6.6)/(1+.045*np.sin(3*angle+.7)+.03*np.cos(5*angle-.4))
    # The old atlas has a single green field. Compose moss, leaf litter and
    # warm shoreline sand with broad hand-directed bands and small markings.
    broad=(np.sin(x*.67+np.sin(z*.43)*1.3)+np.cos(z*.73-x*.36))*.5
    small=np.sin(x*3.8+z*2.1)*np.cos(z*3.1-x*1.8)
    grass=np.clip((r-1.38)*5,0,1)*np.clip((15.8-np.maximum(abs(x),abs(z)))*.65,0,1)
    green=np.array([69,113,58],dtype=np.float32)
    moss=np.array([97,121,59],dtype=np.float32)
    moss_weight=np.clip(.36+.23*broad+.09*small,0,1)*grass
    result=src*(1-moss_weight[...,None])+moss*moss_weight[...,None]
    # Extend the beach beyond the narrow original sand strip, but preserve
    # visible grass at the outer edge and the lakebed below the water surface.
    beach=np.clip((1.51-r)/.19,0,1)*np.clip((r-1.03)/.10,0,1)
    beach*=.86+.10*broad
    sand=np.stack((194+13*broad+7*small,159+11*broad+5*small,105+7*broad+4*small),axis=-1)
    result=result*(1-beach[...,None])+sand*beach[...,None]
    # Forest floor fragments and low stylized grass strokes, drawn in world
    # coordinates with a fixed seed, avoid a repeating screen-space overlay.
    im=Image.fromarray(np.uint8(np.clip(result,0,255)),'RGB')
    draw=ImageDraw.Draw(im,'RGB');rng=np.random.default_rng(5017)
    for _ in range(6400):
        px=int(rng.integers(0,size));py=int(rng.integers(0,size))
        rr=float(r[py,px]);edge=max(abs(float(x[py,px])),abs(float(z[py,px])))
        if edge>16 or rr<1.07:continue
        if rr<1.48:
            colour=[(230,195,132),(145,115,78),(213,179,113)][int(rng.integers(0,3))]
            w=int(rng.integers(1,4));draw.line((px,py,px+w,py-1),fill=colour,width=1)
        else:
            colour=[(104,130,61),(43,92,55),(164,128,69),(126,146,67)][int(rng.integers(0,4))]
            length=int(rng.integers(2,7))
            draw.line((px,py,px+int(rng.integers(-2,3)),py-length),fill=colour,width=1)
    return im

def main(src,dst):
    if src.resolve()==dst.resolve() or dst.exists():raise ValueError('new output path required')
    image=atlas();doc,blob=read_glb(src)
    # This GLB is the separate authored candidate. Historical source meshes,
    # textures and nodes remain byte-for-byte in the file, but their 48 weak
    # plant instances are removed from the active scene in favour of the
    # connected replacements generated in the authored add-on.
    pattern=re.compile(r'jungle-plant-(\d+)-anime_(curved_leaves|leaf_stems)$')
    old=[i for i,n in enumerate(doc['nodes']) if pattern.fullmatch(n.get('name',''))]
    if len(old)!=96 or {int(pattern.fullmatch(doc['nodes'][i]['name']).group(1)) for i in old}!=set(range(48)):
        raise ValueError('unexpected historical R4 plant instances')
    active=doc['scenes'][0]['nodes']
    if any(i not in active for i in old):raise ValueError('historical plant already inactive')
    doc['scenes'][0]['nodes']=[i for i in active if i not in set(old)]
    if not any(n.get('name')=='r5_visible-stems' for n in doc['nodes']):raise ValueError('replacement plants absent')
    indices=[i for i,obj in enumerate(doc['images']) if obj.get('name')=='r5-ground-baked']
    if len(indices)!=1:raise ValueError('expected one R5 terrain image')
    stream=io.BytesIO();image.save(stream,format='PNG',optimize=True)
    view=append_view(doc,blob,stream.getvalue())
    doc['images'][indices[0]]['bufferView']=view
    doc['images'][indices[0]]['name']='r5-authored-ground'
    dst.parent.mkdir(parents=True,exist_ok=True);write_glb(dst,doc,blob)
    image.save(dst.with_suffix('.terrain.png'))
    print('authored ground',dst, 'image bytes',len(stream.getvalue()))

if __name__=='__main__':main(Path(sys.argv[1]),Path(sys.argv[2]))
