#!/usr/bin/env python3
import subprocess,sys
from pathlib import Path
from m7b_v6_color_eval import evaluate
low,high,source,reference,dest=map(Path,sys.argv[1:6]);dest.mkdir(parents=True,exist_ok=True)
subprocess.run([low,source,dest,'2','--color'],check=True);subprocess.run([high,reference,dest,'2','--color'],check=True)
rows=evaluate(dest,dest/'edge.json');assert len(rows)==4 and all(r['edge_pixels']>0 and 0<=r['linear_rgb_mae']<=1 for r in rows)
print('PASS fractional-edge RGB comparison, both policies')
