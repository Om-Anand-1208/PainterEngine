#!/usr/bin/env python3
"""Create an approximate opaque base-colour-only research GLB from Poly Haven glTF."""
import argparse,io,json,struct
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser();p.add_argument('input',type=Path);p.add_argument('output',type=Path);a=p.parse_args();doc=json.loads(a.input.read_text());base=a.input.parent
raw=bytearray((base/doc['buffers'][0]['uri']).read_bytes());assert len(raw)==doc['buffers'][0]['byteLength'];raw.extend(b'\0'*(-len(raw)%4));off=len(raw)
with Image.open(base/'textures/tree_stump_01_diff_1k.jpg') as im:
 if im.info.get('icc_profile'):raise ValueError('unsupported ICC')
 png=io.BytesIO();im.convert('RGB').save(png,format='PNG');texture=png.getvalue()
raw.extend(texture);view=len(doc['bufferViews']);doc['bufferViews'].append({'buffer':0,'byteOffset':off,'byteLength':len(texture)});doc['images']=[{'bufferView':view,'mimeType':'image/png'}];doc['textures']=[{'source':0,'sampler':0}];doc['samplers']=[{'wrapS':10497,'wrapT':10497,'magFilter':9729,'minFilter':9987}];doc['materials']=[{'name':'CC0 stump base-colour-only research control','pbrMetallicRoughness':{'baseColorTexture':{'index':0},'metallicFactor':0,'roughnessFactor':1}}];doc['buffers']=[{'byteLength':len(raw)}];raw.extend(b'\0'*(-len(raw)%4));j=json.dumps(doc,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4);body=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw;a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(struct.pack('<4sII',b'glTF',2,len(body)+12)+body)
