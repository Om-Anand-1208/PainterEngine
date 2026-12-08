#!/usr/bin/env python3
"""Re-encode Blender RGBA PNGs to untagged opaque RGB for restricted GLB.
This does not change meshes, UVs or materials. Blender export must use sRGB.
"""
import io,json,struct,sys
from pathlib import Path
from PIL import Image
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'tasks/m8c_art_code'))
from retexture_glb import parse

def convert(source,dest,replacement=None):
 doc,raw=parse(source.read_bytes());raw=bytearray(raw)
 for image in doc.get('images',[]):
  if image.get('mimeType')!='image/png' or 'bufferView' not in image:raise ValueError('embedded PNG required')
  old=doc['bufferViews'][image['bufferView']];start=old.get('byteOffset',0);end=start+old['byteLength']
  image_bytes=Path(replacement).read_bytes() if replacement else raw[start:end]
  with Image.open(io.BytesIO(image_bytes)) as im:
   im=im.convert('RGBA')
   if im.getchannel('A').getextrema()!=(255,255):raise ValueError('transparent PNG rejected')
   rgb=Image.frombytes('RGB',im.size,im.convert('RGB').tobytes());buf=io.BytesIO();rgb.save(buf,format='PNG')
  raw.extend(b'\0'*(-len(raw)%4));offset=len(raw);data=buf.getvalue();raw.extend(data)
  doc['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':len(data)});image['bufferView']=len(doc['bufferViews'])-1
 doc['buffers'][0]['byteLength']=len(raw);raw.extend(b'\0'*(-len(raw)%4));j=json.dumps(doc,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4)
 chunks=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw
 dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(struct.pack('<4sII',b'glTF',2,len(chunks)+12)+chunks)
if __name__=='__main__':
 if len(sys.argv) not in (3,4):raise SystemExit('usage: normalize source.glb dest.glb [replacement.png]')
 convert(Path(sys.argv[1]),Path(sys.argv[2]),Path(sys.argv[3]) if len(sys.argv)==4 else None)
