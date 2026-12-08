#!/usr/bin/env python3
"""Local comparison, NOT a substitute for actual production Vulkan captures."""
import argparse
from pathlib import Path
from PIL import Image,ImageDraw
from perspective_preview import render

def main():
    p=argparse.ArgumentParser();p.add_argument('assets',type=Path);p.add_argument('output',type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    sheet=Image.new('RGB',(1440,940),'#232b32');d=ImageDraw.Draw(sheet)
    for j,(eye,target) in enumerate([((.2,1.8,5.8),(0,1.65,0)),((3.2,1.85,4.6),(0,1.65,0))]):
        for i,k in enumerate(('control','neutral','micro')):
            im=render(a.assets/f'hero-{k}.glb',True,480,420,eye_pos=eye,target_pos=target);im.save(a.output/f'{k}-{j}.png');sheet.paste(im,(i*480,j*470+32));d.text((i*480+12,j*470+8),f'{k} | {"front" if j==0 else "oblique"}',fill='white')
    sheet.save(a.output/'hero-comparison.png')
if __name__=='__main__':main()
