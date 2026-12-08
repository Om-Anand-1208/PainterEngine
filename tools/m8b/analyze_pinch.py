"""Compare cropped phone images to a centered optical zoom prediction (not a pixel identity test)."""
import argparse,json
from pathlib import Path
import numpy as np
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('before',type=Path);p.add_argument('after',type=Path);p.add_argument('--factor',type=float,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
before=Image.open(a.before).convert('RGB');after=Image.open(a.after).convert('RGB')
if before.size!=after.size or before.size!=(1600,600) or a.factor<=1:raise SystemExit('Expected matching 1600x600 cropped screenshots and zoom > 1')
w,h=before.size;cx,cy=w/2,285 # status-area crop places physical center at y=285
estimate=before.transform((w,h),Image.Transform.EXTENT,(cx-w/(2*a.factor),cy-h/(2*a.factor),cx+w/(2*a.factor),cy+h/(2*a.factor)),resample=Image.Resampling.BILINEAR)
x=np.asarray(estimate)[125:430,480:1080,:].astype(int);y=np.asarray(after)[125:430,480:1080,:].astype(int);delta=np.abs(x-y)
result={'factor':a.factor,'roi_pixels':int(delta.shape[0]*delta.shape[1]),'mean_absolute_channel_error':float(delta.mean()),'median_absolute_channel_error':float(np.median(delta)),'pixel_fraction_all_channels_within_8':float(np.mean(np.max(delta,axis=2)<=8)),'limitations':'Image resampling and the fixed-size HUD contribute to error; this is a screenshot consistency check, not exact GPU identity.'}
a.output.write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(result))
