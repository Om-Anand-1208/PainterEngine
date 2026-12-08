#!/usr/bin/env python3
"""Build a PRIVATE visual review sheet: target vs actual production A/B captures.
No image-similarity score: unmatched camera, layout and subject invalidate it.
Never commit the output sheet or reference. Preserve unedited source captures.
"""
import argparse
from pathlib import Path
from PIL import Image,ImageDraw,ImageOps

def build(target,captures,out):
    if not captures:raise ValueError('provide at least one GPU capture')
    if len(captures)>6:raise ValueError('maximum six captures per board')
    w=768;h=460;sheet=Image.new('RGB',(2*w,100+h*len(captures)), '#17212b');d=ImageDraw.Draw(sheet)
    d.text((20,16),'PRIVATE ART REVIEW | Reference only; NOT a texture or rendered game output',fill='white')
    ref=Image.open(target).convert('RGB');ref=ImageOps.contain(ref,(w-32,h*len(captures)+40));sheet.paste(ref,((w-ref.width)//2,48));d.text((20,48+ref.height+4),'Original user-supplied target frame',fill='white')
    for i,path in enumerate(captures):
        im=ImageOps.contain(Image.open(path).convert('RGB'),(w-20,h-42));x=w+(w-im.width)//2;y=48+i*h
        d.text((w+10,y),f'Capture {i+1}: {path.name}',fill='white');sheet.paste(im,(x,y+24))
    sheet.save(out)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--target',type=Path,required=True);p.add_argument('--capture',type=Path,action='append',required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();build(a.target,a.capture,a.output)
