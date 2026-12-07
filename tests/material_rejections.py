import copy,json,struct,subprocess,sys,tempfile
from pathlib import Path
data=Path(sys.argv[2]).read_bytes()
n=struct.unpack_from('<I',data,12)[0]
base=json.loads(data[20:20+n]); rest=data[20+n:]
def check(name, mutate, content=rest):
    obj=copy.deepcopy(base); mutate(obj)
    raw=json.dumps(obj,separators=(',',':')).encode(); raw+=b' '*(-len(raw)%4)
    body=struct.pack('<I4s',len(raw),b'JSON')+raw+content
    with tempfile.TemporaryDirectory() as tmp:
        p=Path(tmp)/(name+'.glb')
        p.write_bytes(struct.pack('<4sII',b'glTF',2,len(body)+12)+body)
        result=subprocess.run([sys.argv[1],str(p)],capture_output=True,text=True,timeout=5)
        assert result.returncode == 1 and str(p) in result.stderr,(name,result.returncode,result.stderr)
check('missing-uv',lambda d:d['meshes'][0]['primitives'][0]['attributes'].pop('TEXCOORD_0'))
check('external-image',lambda d:d['images'][0].update(uri='outside.png'))
check('jpeg',lambda d:d['images'][0].update(mimeType='image/jpeg'))
check('uv-set',lambda d:d['materials'][0]['pbrMetallicRoughness']['baseColorTexture'].update(texCoord=1))
check('bad-sampler',lambda d:d['samplers'][0].update(wrapS=1234))
check('alpha',lambda d:d['materials'][0].update(alphaMode='BLEND'))
check('mask-missing-uv',lambda d:(d['materials'][0].update(alphaMode='MASK'),d['meshes'][0]['primitives'][0]['attributes'].pop('TEXCOORD_0')))
check('mask-invalid',lambda d:d['materials'][0].update(alphaMode='MASK',alphaCutoff=1.5))
check('double-sided-blend',lambda d:d['materials'][0].update(doubleSided=True,alphaMode='BLEND'))
bad=bytearray(rest)
image_offset=base['bufferViews'][base['images'][0]['bufferView']]['byteOffset']
bad[8+image_offset]=0
check('corrupt-png',lambda d:None,bad)
print('Unsupported texture and PNG rejections passed')
