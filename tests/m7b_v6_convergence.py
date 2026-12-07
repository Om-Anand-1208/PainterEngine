#!/usr/bin/env python3
import sys
from pathlib import Path
import numpy as np
from m7b_v6_reference_eval import read_mask,reduce_reference
p4,p8=map(Path,sys.argv[1:3]);a=sorted(p4.glob('*.pgm'));b=sorted(p8.glob('*.pgm'))
if not a or [x.name for x in a]!=[x.name for x in b]:raise ValueError('matching frame names required')
for index,(x,y) in enumerate(zip(a,b)):
 ref4=reduce_reference(read_mask(x),(180,320));ref8=reduce_reference(read_mask(y),(180,320));diff=np.abs(ref4-ref8);support=(ref4>0)|(ref8>0)
 print(f'frame {index}: 4x area {ref4.sum():.5f}, 8x area {ref8.sum():.5f}, mean abs difference {diff.mean():.8f}, support mean abs {(diff[support].mean() if support.any() else 0):.8f}')
