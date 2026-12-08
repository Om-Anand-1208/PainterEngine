#!/usr/bin/env python3
"""Regression checks for matched source-derived controls and UV bake export."""
import json,sys,struct
from pathlib import Path
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'tasks/m8c_art_code'))
from retexture_glb import parse
controls=root/'assets/research/m8c-r2/material-controls';manifest=json.loads((controls/'manifest.json').read_text());assert len(manifest)==6
# Accessor layouts, positions, normals, UVs, indices and nodes are identical.
reference=None
for entry in manifest:
 doc,data=parse((controls/(entry['name']+'.glb')).read_bytes());mesh=doc['meshes'][0]['primitives'][0];parts=[]
 for index in [*mesh['attributes'].values(),mesh['indices']]:
  acc=doc['accessors'][index];v=doc['bufferViews'][acc['bufferView']];off=v.get('byteOffset',0);parts.append(data[off:off+v['byteLength']])
 if reference is None:reference=parts
 else:assert parts==reference,'matched controls changed geometry'
for p in ('segment.glb','segment-base.glb'):
 doc,_=parse((root/'assets/research/m8c-r2/segment'/p).read_bytes())
 assert len(doc['meshes'])==1 and len(doc['images'])==1
 for material in doc['materials']:
  assert 'normalTexture' not in material and 'occlusionTexture' not in material
  assert 'metallicRoughnessTexture' not in material.get('pbrMetallicRoughness',{})
a,_=parse((root/'assets/research/m8c-r2/segment/segment.glb').read_bytes());b,_=parse((root/'assets/research/m8c-r2/segment/segment-base.glb').read_bytes())
assert a['meshes']==b['meshes'] and a['accessors']==b['accessors'] and a['nodes']==b['nodes']
print('PASS matched six control meshes and base/AO UV geometry; unsupported texture slots absent')
