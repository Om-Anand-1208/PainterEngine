#!/usr/bin/env python3
"""Generate deterministic camera paths and summarize paired binary GPU masks.
Masks must be actual isolated foliage coverage readbacks (0/255), NOT thresholded beauty frames.
Adjacent-frame differences include legitimate motion, not a direct flicker measure.
"""
import argparse,csv,json,math
from pathlib import Path
from PIL import Image
import numpy as np

def poses(n=240):
    if n<2:raise ValueError('at least two frames')
    result=[]
    for i in range(n):
        t=i/(n-1);a=math.pi*.9*t;d=7+14*math.sin(math.pi*t)**2
        result.append({'frame':i,'eye':[d*math.sin(a),3.5+2*math.sin(math.pi*t),d*math.cos(a)],'target':[0,3.7,0]})
    return result

def load_mask(p):
    with Image.open(p) as im:
        if im.mode!='L':raise ValueError(f'{p}: expected L mask')
        a=np.array(im)
    if not np.isin(a,[0,255]).all():raise ValueError(f'{p}: expected binary pixels')
    return a!=0

def compare(a,b):
    pa=sorted(a.glob('*.png'));pb=sorted(b.glob('*.png'))
    if not pa or [p.name for p in pa]!=[p.name for p in pb]:raise ValueError('paired frame filenames required')
    prev=[None,None];rows=[]
    for p,q in zip(pa,pb):
        x,y=load_mask(p),load_mask(q)
        if x.shape!=y.shape:raise ValueError('paired shape mismatch')
        if prev[0] is not None and x.shape!=prev[0].shape:raise ValueError('frame shape mismatch')
        union=np.count_nonzero(x|y);intersection=np.count_nonzero(x&y)
        rows.append([p.name,x.size,int(x.sum()),int(y.sum()),int(y.sum())-int(x.sum()),float(intersection/union) if union else 1.,*[None if old is None else int(np.count_nonzero(z!=old)) for z,old in zip((x,y),prev)]])
        prev=[x,y]
    return rows

def main():
    p=argparse.ArgumentParser();sub=p.add_subparsers(dest='action',required=True);s=sub.add_parser('path');s.add_argument('output',type=Path);s.add_argument('--frames',type=int,default=240);s=sub.add_parser('compare');s.add_argument('ordinary',type=Path);s.add_argument('coverage',type=Path);s.add_argument('output',type=Path);a=p.parse_args()
    if a.action=='path':a.output.write_text(json.dumps(poses(a.frames),indent=2)+'\n')
    else:
        rows=compare(a.ordinary,a.coverage)
        with a.output.open('w',newline='') as f:
            w=csv.writer(f);w.writerow(['frame','pixels','ordinary_kept','coverage_kept','delta_kept','paired_iou','ordinary_adjacent_changed','coverage_adjacent_changed']);w.writerows(rows)
if __name__=='__main__':main()
