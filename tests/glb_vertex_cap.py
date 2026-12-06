import json,struct,subprocess,sys,tempfile
from pathlib import Path
n=1_000_001
positions=bytearray(n*12)
struct.pack_into('<9f',positions,0,0,0,0,1,0,0,0,1,0)
normal=struct.pack('<3f',0,0,1)*n
indices=struct.pack('<3H',0,1,2)
payload=positions+normal+indices
data={'asset':{'version':'2.0'},'buffers':[{'byteLength':len(payload)}],
      'bufferViews':[{'buffer':0,'byteOffset':0,'byteLength':len(positions)},
      {'buffer':0,'byteOffset':len(positions),'byteLength':len(normal)},
      {'buffer':0,'byteOffset':len(positions)+len(normal),'byteLength':len(indices)}],
      'accessors':[{'bufferView':0,'componentType':5126,'count':n,'type':'VEC3'},
      {'bufferView':1,'componentType':5126,'count':n,'type':'VEC3'},
      {'bufferView':2,'componentType':5123,'count':3,'type':'SCALAR'}],
      'meshes':[{'primitives':[{'attributes':{'POSITION':0,'NORMAL':1},'indices':2}]}],
      'nodes':[{'mesh':0}],'scenes':[{'nodes':[0]}]}
raw=json.dumps(data,separators=(',',':')).encode()
raw+=b' '*(-len(raw)%4)
payload+=b'\0'*(-len(payload)%4)
body=struct.pack('<I4s',len(raw),b'JSON')+raw+struct.pack('<I4s',len(payload),b'BIN\0')+payload
with tempfile.TemporaryDirectory() as directory:
    path=Path(directory)/'vertex-cap.glb'
    path.write_bytes(struct.pack('<4sII',b'glTF',2,len(body)+12)+body)
    result=subprocess.run([sys.argv[1],str(path)],capture_output=True,text=True,timeout=15)
    assert result.returncode==1 and 'Vertex limit exceeded' in result.stderr,(result.returncode,result.stderr)
print('Valid backing data rejected by vertex cap')
