#!/usr/bin/env python3
"""Build same-geometry, research-only GLB controls by replacing the embedded PNG."""
import argparse,json,struct
from pathlib import Path
p=argparse.ArgumentParser(); p.add_argument('source',type=Path);p.add_argument('texture',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
b=a.source.read_bytes();magic,version,total=struct.unpack_from('<4sII',b);assert magic==b'glTF' and version==2 and total==len(b)
n,typ=struct.unpack_from('<I4s',b,12);assert typ==b'JSON';doc=json.loads(b[20:20+n]); q=20+n; size,typ=struct.unpack_from('<I4s',b,q);assert typ==b'BIN\0';raw=bytearray(b[q+8:q+8+size]); idx=doc['images'][0]['bufferView'];view=doc['bufferViews'][idx];pos=view.get('byteOffset',0);assert pos+view['byteLength']<=len(raw) and all(v.get('byteOffset',0)<=pos for v in doc['bufferViews']);raw=raw[:pos]+a.texture.read_bytes();view['byteLength']=len(a.texture.read_bytes());doc['buffers'][0]['byteLength']=len(raw);raw.extend(b'\0'*(-len(raw)%4));j=json.dumps(doc,separators=(',',':'),sort_keys=True).encode();j+=b' '*(-len(j)%4);body=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(raw),b'BIN\0')+raw;a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(struct.pack('<4sII',b'glTF',2,len(body)+12)+body)
