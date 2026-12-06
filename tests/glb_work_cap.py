import json
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

original = Path(sys.argv[2]).read_bytes()
size = struct.unpack_from('<I',original,12)[0]
data = json.loads(original[20:20+size])
rest = original[20+size:]
binary = bytearray(rest[8:8+struct.unpack_from('<I',rest,0)[0]])
offset = len(binary)
binary += struct.pack('<3H',0,1,2) * 1001
data['buffers'][0]['byteLength'] = len(binary)
data['bufferViews'].append({'buffer':0,'byteOffset':offset,'byteLength':6006})
data['accessors'].append({'bufferView':len(data['bufferViews'])-1,'componentType':5123,'count':3003,'type':'SCALAR'})
data['meshes'][0]['primitives'][0]['indices'] = len(data['accessors'])-1
data['nodes'] = [{'children':list(range(1,9993))}] + [{'mesh':0} for _ in range(9992)]
data['scenes'] = [{'nodes':[0]}]
encoded = json.dumps(data,separators=(',',':')).encode()
encoded += b' ' * (-len(encoded)%4)
binary += b'\0' * (-len(binary)%4)
body=struct.pack('<I4s',len(encoded),b'JSON')+encoded+struct.pack('<I4s',len(binary),b'BIN\0')+binary
with tempfile.TemporaryDirectory() as directory:
    path=Path(directory)/'work-cap.glb'
    path.write_bytes(struct.pack('<4sII',b'glTF',2,len(body)+12)+body)
    p=subprocess.run([sys.argv[1],str(path)],capture_output=True,text=True,timeout=15)
    assert p.returncode == 1 and 'Expanded scene work limit exceeded' in p.stderr, (p.returncode,p.stderr)
print('Expanded index work limit passed')
