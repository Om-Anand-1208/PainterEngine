#!/usr/bin/env python3
import json,shutil,sys
from pathlib import Path
from PIL import Image
import numpy as np
from m7b_v6_reference_eval import read_mask,reduce_reference
root=Path(sys.argv[1]);out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
for name in ('summary.json','per-frame.csv'):
 text=(root/'metrics'/name).read_text();(out/('reference-240-'+name)).write_text(text.replace('\r\n','\n'))
for i in (0,60,120,180,239):
 for policy in ('ordinary','coverage'):
  with Image.open(root/policy/f'{i:03}.pgm') as im:im.save(out/f'reference-{policy}-{i:03}.png')
 ref=reduce_reference(read_mask(root/'reference'/f'{i:03}.pgm'),(180,320));Image.fromarray(np.rint(ref*255).astype('uint8')).save(out/f'reference-fraction-{i:03}.png')
print('exported metrics and selected actual GPU masks')
