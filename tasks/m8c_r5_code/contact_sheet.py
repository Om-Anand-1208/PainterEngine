"""Make a side-by-side evidence sheet from actual phone screenshots.
No image enhancement or pixel edits except resampling and labels."""
import argparse
from pathlib import Path
from PIL import Image,ImageDraw,ImageOps
def sheet(before,after,output):
    images=[Image.open(p).convert('RGB') for p in (before,after)]
    if images[0].size!=images[1].size:raise ValueError('capture sizes must match')
    w=min(1280,images[0].width);h=round(w*images[0].height/images[0].width)
    canvas=Image.new('RGB',(w,2*(h+34)),(26,33,39));d=ImageDraw.Draw(canvas)
    for i,(im,label) in enumerate(zip(images,['R4 control (unretouched)','R5 candidate (unretouched)'])):
        y=i*(h+34);d.text((12,y+10),label,fill=(255,255,255))
        canvas.paste(im.resize((w,h),Image.Resampling.LANCZOS),(0,y+34))
    canvas.save(output)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('before',type=Path);p.add_argument('after',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
    sheet(a.before,a.after,a.output)
