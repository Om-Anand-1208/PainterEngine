#!/usr/bin/env python3
"""Same geometry and lighting control GLBs for R3 material research."""
from pathlib import Path
import sys,hashlib,json
from PIL import Image
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'tasks/m8c_art_code'))
from mesh_v6 import Geometry,write_glb
OUT=ROOT/'assets/research/m8c-r3/controls';OUT.mkdir(parents=True,exist_ok=True)
items={
 'stone-source':'assets/research/m8c-r3/sandstone/source.png',
 'stone-r2-ramp':'assets/research/m8c-r3/sandstone/r2-ramp.png',
 'stone-r3-ramp':'assets/research/m8c-r3/sandstone/ramp.png',
 'stone-r3-abstract':'assets/research/m8c-r3/sandstone/abstract.png',
 'stone-hand-painted':'assets/research/m8c-r3/inputs/rock_02.png',
 'wood-source':'assets/research/m8c-r3/wood/source.png',
 'wood-r2-ramp':'assets/art-source/m8c-r2/wood-anime.png',
 'wood-r3-ramp':'assets/research/m8c-r3/wood/ramp.png',
 'wood-r3-abstract':'assets/research/m8c-r3/wood/abstract.png'}
g=Geometry();g.box(-1.2,1.2,0,3,-.4,.4,.10);rows=[]
for name,src in items.items():
 im=Image.open(ROOT/src).convert('RGB').resize((1024,1024),Image.Resampling.LANCZOS);im=Image.frombytes('RGB',im.size,im.tobytes())
 b=write_glb({'control':(g,'surface')},[('control','control',(0,0,0))],{'surface':(im,False)})
 (OUT/(name+'.glb')).write_bytes(b);rows.append({'name':name,'source':src,'source_sha256':hashlib.sha256((ROOT/src).read_bytes()).hexdigest(),'glb_sha256':hashlib.sha256(b).hexdigest()})
(OUT/'manifest.json').write_text(json.dumps(rows,indent=2)+'\n');print(len(rows),'matched controls')
