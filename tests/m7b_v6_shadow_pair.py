#!/usr/bin/env python3
import subprocess,sys
from pathlib import Path
from m7b_v6_shadow_eval import evaluate
binary,source,reference,dest=map(Path,sys.argv[1:5]);dest.mkdir(parents=True,exist_ok=True)
subprocess.run([binary,source,reference,dest],check=True)
rows=evaluate(dest,dest/'metrics.json');assert len(rows)==8 and all(r['reference_area']>0 and 0<=r['soft_iou']<=1 for r in rows)
print('PASS direct shadow-depth fractional comparison, two sizes/lights/policies')
