#!/usr/bin/env python3
"""Convert real GPU readbacks into compact review clips and paired-mask metrics."""
import csv,importlib.util,statistics,sys
from pathlib import Path
from PIL import Image,ImageDraw
root=Path(__file__).resolve().parents[1];source=Path(sys.argv[1]);out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
spec=importlib.util.spec_from_file_location('motion_probe',root/'tasks/m7b_growth_code/motion_probe.py');probe=importlib.util.module_from_spec(spec);spec.loader.exec_module(probe)
selected=(0,60,120,180,239)
for policy in ('ordinary','coverage'):
 folder=source/policy;converted=folder/'mask-png';converted.mkdir(exist_ok=True)
 for p in sorted((folder/'masks').glob('*.pgm')):
  with Image.open(p) as im:im.save(converted/(p.stem+'.png'),optimize=True)
 frames=[]
 for p in sorted((folder/'beauty').glob('*.ppm')):
  with Image.open(p) as im:frames.append(im.convert('P',palette=Image.Palette.ADAPTIVE,colors=128))
 if len(frames)!=240:raise ValueError('expected 240 beauty frames')
 frames[0].save(out/(policy+'-motion.gif'),save_all=True,append_images=frames[1:],duration=33,loop=0,optimize=False)
 sheet=Image.new('RGB',(320*3,180*2),(24,28,30));d=ImageDraw.Draw(sheet)
 for n,idx in enumerate(selected):
  image=frames[idx].convert('RGB');sheet.paste(image,((n%3)*320,(n//3)*180));d.text(((n%3)*320+5,(n//3)*180+5),f'frame {idx}',fill='white');Image.open(converted/f'{idx:03}.png').save(out/f'{policy}-mask-{idx:03}.png')
 sheet.save(out/(policy+'-contact.png'))
rows=probe.compare(source/'ordinary/mask-png',source/'coverage/mask-png')
with (out/'paired-masks.csv').open('w',newline='') as f:
 w=csv.writer(f,lineterminator='\n');w.writerow(['frame','pixels','ordinary_kept','coverage_kept','delta_kept','paired_iou','ordinary_adjacent_changed','coverage_adjacent_changed']);w.writerows(rows)
print('frames',len(rows),'iou min',min(row[5] for row in rows),'median',statistics.median(row[5] for row in rows),'delta range',min(row[4] for row in rows),max(row[4] for row in rows))
