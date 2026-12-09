#!/usr/bin/env python3
"""Capture unchanged R3 control geometry under two lights and three views."""
import os,re,subprocess,sys
from pathlib import Path
from PIL import Image,ImageDraw
root=Path(__file__).resolve().parents[2];out=root/'docs/evidence/m8cr3/material-controls';out.mkdir(parents=True,exist_ok=True)
for asset in sorted((root/'assets/research/m8c-r3/controls').glob('*.glb')):
 target=out/asset.stem;target.mkdir(exist_ok=True)
 result=subprocess.run([str(root/'build/debug/m8c_hero_gpu'),str(asset),str(target),'bright'],cwd=root,env=dict(os.environ,VK_LAYER_VALIDATE_SYNC='1'),capture_output=True,text=True,timeout=80)
 (target/'render.log').write_text(result.stdout.replace(str(root),'$PROJECT')+result.stderr.replace(str(root),'$PROJECT'))
 if result.returncode:raise RuntimeError(asset.name+' failed; see render.log')
 dimensions=re.findall(r'width=(\d+) height=(\d+)',result.stdout)
 if len(dimensions)!=6:raise RuntimeError('missing capture dimensions')
 for raw in sorted(target.glob('*.bgra')):
  width,height=map(int,dimensions[0]);im=Image.frombytes('RGBA',(width,height),raw.read_bytes(),'raw','BGRA');im.convert('RGB').save(raw.with_suffix('.png'));raw.unlink()
 print(asset.stem,flush=True)
for prefix in ('stone','wood'):
 names=sorted(p for p in out.glob(prefix+'-*') if p.is_dir());w,h=400,260
 sheet=Image.new('RGB',(w*len(names),h+30),'white');draw=ImageDraw.Draw(sheet)
 for i,d in enumerate(names):
  im=Image.open(d/'sun0-view0.png');im.thumbnail((w,h));sheet.paste(im,(i*w+(w-im.width)//2,0));draw.text((i*w+4,h+3),d.name,fill='black')
 sheet.save(out/(prefix+'-comparison.png'))
