import json,struct,sys
from pathlib import Path
data=Path(sys.argv[1]).read_bytes()
size=struct.unpack_from('<I',data,12)[0]
obj=json.loads(data[20:20+size])
step = float(sys.argv[3]) if len(sys.argv)>3 else .025
for i,node in enumerate(obj['nodes']):
    if 'mesh' in node: node['translation'][2]=i*step
chunk=json.dumps(obj,separators=(',',':')).encode()
chunk+=b' '*(-len(chunk)%4)
body=struct.pack('<I4s',len(chunk),b'JSON')+chunk+data[20+size:]
Path(sys.argv[2]).write_bytes(struct.pack('<4sII',b'glTF',2,len(body)+12)+body)
