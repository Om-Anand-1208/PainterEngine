#!/usr/bin/env python3
"""Create a diagnostic copy with base-level-only linear sampling. Keep BIN intact."""
import argparse,json,struct
from pathlib import Path

def convert(src,dst):
    b=src.read_bytes();magic,version,length=struct.unpack_from('<4sII',b);assert magic==b'glTF' and version==2 and length==len(b)
    n,t=struct.unpack_from('<I4s',b,12);assert t==b'JSON';doc=json.loads(b[20:20+n]);tail=b[20+n:]
    for s in doc['samplers']:s.update(minFilter=9729,magFilter=9729)
    j=json.dumps(doc,sort_keys=True,separators=(',',':')).encode();j+=b' '*(-len(j)%4);body=struct.pack('<I4s',len(j),b'JSON')+j+tail;out=struct.pack('<4sII',b'glTF',2,len(body)+12)+body
    if src.resolve()==dst.resolve() or (dst.exists() and dst.read_bytes()!=out):raise FileExistsError(dst)
    dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(out)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('destination',type=Path);a=p.parse_args();convert(a.source,a.destination)
