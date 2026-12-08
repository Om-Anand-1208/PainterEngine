#!/usr/bin/env python3
"""Build matched-geometry material controls from authorized local sources."""
import hashlib,json,sys
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'tasks/m8c_r2_code'))
from mesh_v6 import Geometry,write_glb

def generate(out):
 out.mkdir(parents=True,exist_ok=True)
 # One chamfered block per file; identical positions, normals, UVs and indices.
 g=Geometry();g.box(-1.2,1.2,0,3.0,-.40,.40,.10)
 sources={
  'rock-raw':ROOT/'research/m7b/inputs/Rock001_1K-JPG_Color.jpg',
  'rock-current':ROOT/'assets/demo/m7b-foliage-v6/stone.png',
  'rock-anime':ROOT/'assets/art-source/m8c-r2/rock-anime.png',
  'wood-raw':ROOT/'research/m7b/inputs/tree_bark_03_diff_1k.jpg',
  'wood-current':ROOT/'assets/demo/m7b-foliage-v6/bark.png',
  'wood-anime':ROOT/'assets/art-source/m8c-r2/wood-anime.png'}
 rows=[]
 for name,path in sources.items():
  im=Image.open(path).convert('RGB').resize((1024,1024),Image.Resampling.LANCZOS)
  # Strip Blender PNG metadata; this restricted importer accepts untagged RGB
  # under its documented sRGB policy and rejects other embedded profiles.
  im=Image.frombytes('RGB',im.size,im.tobytes())
  raw=write_glb({'material_control':(g,'surface')},[('control','material_control',(0,0,0))],{'surface':(im,False)})
  target=out/(name+'.glb');target.write_bytes(raw)
  rows.append({'name':name,'input':str(path.relative_to(ROOT)),'input_sha256':hashlib.sha256(path.read_bytes()).hexdigest(),'glb_sha256':hashlib.sha256(raw).hexdigest(),'triangles':len(g.idx)//3,'draws':1})
 (out/'manifest.json').write_text(json.dumps(rows,indent=2)+'\n');print(json.dumps(rows,indent=2))
if __name__=='__main__':
 import argparse
 p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);generate(p.parse_args().output)
