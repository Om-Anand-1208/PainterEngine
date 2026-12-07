#!/usr/bin/env python3
"""Evaluate alpha scaling on *read back* Vulkan mips; does not change engine assets."""
import argparse, collections, csv
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('directory',type=Path);args=p.parse_args()
base=(args.directory/'alpha-0.bin').read_bytes();reference=sum(x>=128 for x in base)/len(base)
w=csv.writer(__import__('sys').stdout,lineterminator='\n');w.writerow(('level','texels','ordinary_retained','ordinary_fraction','candidate_retained','candidate_fraction','alpha_scale','reference_fraction'))
for level in range(11):
 data=(args.directory/f'alpha-{level}.bin').read_bytes(); histogram=collections.Counter(data);n=len(data)
 ordinary=sum(histogram[a] for a in range(128,256)); candidates=[]
 for threshold in range(1,256):
  retained=sum(histogram[a] for a in range(threshold,256));candidates.append((abs(retained/n-reference),abs(threshold-128),threshold,retained))
 _,_,threshold,retained=min(candidates)
 w.writerow((level,n,ordinary,f'{ordinary/n:.8f}',retained,f'{retained/n:.8f}',f'{128/threshold:.6f}',f'{reference:.8f}'))
