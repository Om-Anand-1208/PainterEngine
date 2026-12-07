#!/usr/bin/env python3
import json,sys
from pathlib import Path
import numpy as np
from PIL import Image
from m7b_v6_reference_eval import read_mask,reduce_reference

def linear(image):
 a=np.asarray(image,dtype=np.float64)/255;return np.where(a<=.04045,a/12.92,((a+.055)/1.055)**2.4)

def evaluate(root,destination):
 root=Path(root);rows=[]
 for path in sorted((root/'reference').glob('*.pgm')):
  f=path.stem;mask=reduce_reference(read_mask(path),(180,320));edge=(mask>0)&(mask<1)
  if not edge.any():raise ValueError('reference has no fractional edge pixels')
  hi=linear(Image.open(root/'reference'/'color'/f'{f}.ppm')).reshape(180,4,320,4,3).mean(axis=(1,3))
  for mode in ('ordinary','coverage'):
   lo=linear(Image.open(root/mode/'color'/f'{f}.ppm'));error=np.abs(lo-hi).mean(axis=2);rows.append({'frame':int(f),'policy':mode,'edge_pixels':int(edge.sum()),'linear_rgb_mae':float(error[edge].mean()),'p95':float(np.percentile(error[edge],95))})
 if not rows:raise ValueError('no reference frames')
 Path(destination).write_text(json.dumps(rows,indent=2)+'\n');return rows
if __name__=='__main__':
 for row in evaluate(sys.argv[1],sys.argv[2]):print(row)
