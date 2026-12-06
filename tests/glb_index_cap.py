import json,struct,subprocess,sys,tempfile
from pathlib import Path
n=3_000_003
positions=struct.pack('<9f',0,0,0,1,0,0,0,1,0)
normals=struct.pack('<9f',0,0,1,0,0,1,0,0,1)
indices=struct.pack('<3H',0,1,2)*(n//3)
payload=positions+normals+indices
data={'asset':{'version':'2.0'},'buffers':[{'byteLength':len(payload)}],
      'bufferViews':[{'buffer':0,'byteOffset':0,'byteLength':len(positions)},
      {'buffer':0,'byteOffset':len(positions),'byteLength':len(normals)},
      {'buffer':0,'byteOffset':len(positions)+len(normals),'byteLength':len(indices)}],
      'accessors':[{'bufferView':0,'componentType':5126,'count':3,'type':'VEC3'},
      {'bufferView':1,'componentType':5126,'count':3,'type':'VEC3'},
      {'bufferView':2,'componentType':5123,'count':n,'type':'SCALAR'}],
      'meshes':[{'primitives':[{'attributes':{'POSITION':0,'NORMAL':1},'indices':2}]}],
      'nodes':[{'mesh':0}],'scenes':[{'nodes':[0]}]}
raw=json.dumps(data,separators=(',',':')).encode();raw+=b' '*(-len(raw)%4)
payload+=b'\0'*(-len(payload)%4)
body=struct.pack('<I4s',len(raw),b'JSON')+raw+struct.pack('<I4s',len(payload),b'BIN\0')+payload
with tempfile.TemporaryDirectory() as directory:
 path=Path(directory)/'index-cap.glb';path.write_bytes(struct.pack('<4sII',b'glTF',2,len(body)+12)+body)
 result=subprocess.run([sys.argv[1],str(path)],capture_output=True,text=True,timeout=15)
 assert result.returncode==1 and 'Unsupported or invalid accessor' in result.stderr,(result.returncode,result.stderr)
print('Valid backing data rejected by accessor count cap')
