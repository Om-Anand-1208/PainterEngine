#!/usr/bin/env python3
import json,sys
from pathlib import Path
from m7b_v6_reference_eval import read_mask,reduce_reference,measures

def evaluate(root,destination):
 root=Path(root);rows=[]
 for size in (512,1024):
  for light in (0,1):
   ref=reduce_reference(read_mask(root/'reference-2048'/f'{light}.pgm'),(size,size))
   for policy in ('ordinary','coverage'):
    low=read_mask(root/f'{policy}-{size}'/f'{light}.pgm');stats,_=measures(low,ref);rows.append({'size':size,'light':light,'policy':policy,**stats})
 Path(destination).write_text(json.dumps(rows,indent=2)+'\n');return rows
if __name__=='__main__':
 for r in evaluate(sys.argv[1],sys.argv[2]):print('size',r['size'],'light',r['light'],r['policy'],'bias',round(r['area_bias'],3),'full MAE',round(r['full_mae'],6),'soft IoU',round(r['soft_iou'],6))
