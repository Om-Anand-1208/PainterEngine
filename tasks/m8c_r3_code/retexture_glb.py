#!/usr/bin/env python3
"""Non-destructive opaque PNG material substitution for our restricted GLB subset.
Append an independent texture/view; leave all old buffer offsets and shared images intact.
Reject masked/nonstandard assets. Does not grant a license to input textures.
"""
import argparse, copy, io, json, struct
from pathlib import Path
from PIL import Image

def parse(data):
    if len(data)<28 or struct.unpack_from('<4sII',data)!=(b'glTF',2,len(data)):raise ValueError('invalid GLB header')
    j,kind=struct.unpack_from('<I4s',data,12);off=20+j
    if kind!=b'JSON' or j%4 or off+8>len(data):raise ValueError('invalid JSON chunk')
    doc=json.loads(data[20:off]);n,kind=struct.unpack_from('<I4s',data,off)
    if kind!=b'BIN\0' or off+8+n!=len(data):raise ValueError('expected one BIN chunk')
    raw=data[off+8:];buffers=doc.get('buffers',[])
    if len(buffers)!=1 or 'uri' in buffers[0] or not 0<=len(raw)-buffers[0]['byteLength']<=3:raise ValueError('unsupported buffer')
    return doc,raw

def replace(data,name,png):
    doc,raw=parse(data); matches=[m for m in doc.get('materials',[]) if m.get('name')==name]
    if len(matches)!=1:raise ValueError('material name must match exactly one material')
    m=matches[0]
    if m.get('alphaMode','OPAQUE')!='OPAQUE':raise ValueError('MASK/BLEND require separate coverage testing')
    with Image.open(io.BytesIO(png)) as im:
        if im.format!='PNG' or im.mode not in ('RGB','RGBA') or im.width*im.height>4_194_304:raise ValueError('expected RGB(A) PNG <= 4M pixels')
        if im.mode=='RGBA' and im.getchannel('A').getextrema()!=(255,255):raise ValueError('opaque texture has transparency')
        # Re-encode to untagged RGB PNG (caller handles colour management before import).
        if any(k in im.info for k in ('icc_profile','gamma','chromaticity')):raise ValueError('convert tagged source to sRGB first')
        b=io.BytesIO();im.convert('RGB').save(b,format='PNG');png=b.getvalue()
    ref=m['pbrMetallicRoughness']['baseColorTexture'];old=doc['textures'][ref['index']]
    if 'extensions' in old or 'extensions' in ref:raise ValueError('unsupported texture extension')
    body=bytearray(raw);body.extend(b'\0'*(-len(body)%4));offset=len(body);body.extend(png)
    doc['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':len(png)})
    doc['images'].append({'bufferView':len(doc['bufferViews'])-1,'mimeType':'image/png'})
    tex=copy.deepcopy(old);tex['source']=len(doc['images'])-1;doc['textures'].append(tex);ref['index']=len(doc['textures'])-1
    doc['buffers'][0]['byteLength']=len(body);body.extend(b'\0'*(-len(body)%4));j=json.dumps(doc,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4)
    chunks=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(body),b'BIN\0')+body
    return struct.pack('<4sII',b'glTF',2,len(chunks)+12)+chunks
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('asset',type=Path);p.add_argument('material');p.add_argument('texture',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
    if a.output.resolve()==a.asset.resolve() or a.output.exists():raise SystemExit('refusing overwrite; use a new output path')
    a.output.write_bytes(replace(a.asset.read_bytes(),a.material,a.texture.read_bytes()))
