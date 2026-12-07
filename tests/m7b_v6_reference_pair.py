#!/usr/bin/env python3
import json,subprocess,sys
from pathlib import Path
from m7b_v6_reference_eval import evaluate
low,high,source,reference,dest=map(Path,sys.argv[1:6])
frames=int(sys.argv[6]) if len(sys.argv)>6 else 2
dest.mkdir(parents=True,exist_ok=True)
subprocess.run([low,source,dest,str(frames)],check=True)
subprocess.run([high,reference,dest,str(frames)],check=True)
summary=evaluate(dest/'ordinary',dest/'coverage',dest/'reference',dest/'metrics')
for policy in ('ordinary','coverage'):
 assert summary[policy]['frames']==frames and 0<=summary[policy]['soft_iou']['median']<=1
print(json.dumps(summary,sort_keys=True))
