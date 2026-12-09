"""Adapt Blender's authored alpha plant to the engine's supported GLB MASK subset."""
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'tools/assets'))
from generate_m8a_terrain import unpack,pack
src=ROOT/'assets/art-source/m8c-r3/anime-broadleaf-plant-raw.glb';out=ROOT/'assets/art-source/m8c-r3/anime-broadleaf-plant.glb'
d,b=unpack(src.read_bytes());leaves=[m for m in d['materials'] if m.get('name')=='anime_leaf_cutout']
if len(leaves)!=1 or leaves[0].get('alphaMode')!='BLEND':raise ValueError('unexpected Blender alpha material')
leaves[0]['alphaMode']='MASK';leaves[0]['alphaCutoff']=.5;leaves[0]['doubleSided']=True
out.write_bytes(pack(d,bytearray(b[:d['buffers'][0]['byteLength']])))
print('normalized MASK plant',out)
