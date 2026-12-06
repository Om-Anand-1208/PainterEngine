import json
import math
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

def near(actual, expected):
    assert len(actual) == len(expected), (actual, expected)
    for a, b in zip(actual, expected):
        assert math.isclose(a, b, abs_tol=2e-6, rel_tol=2e-6), (actual, expected)

def run(index_type, use_matrix, colour16=False, rotation=False, uv8=False, defaults=False, nonindexed=False, extreme_normal=False):
    positions = [(1,2,0), (3,2,0), (1,4,0)]
    colours = [(255,128,0,255), (0,255,64,255), (64,0,255,255)]
    uvs = [(0,255),(128,64),(255,0)] if uv8 else [(0,65535),(32768,16384),(65535,0)]
    payload = bytearray()
    normal = 3.4e38 if extreme_normal else 2
    for p,c,uv in zip(positions,colours,uvs):
        if uv8:
            uv = tuple(x * 257 for x in uv)
        if colour16:
            payload.extend(struct.pack('<3f3f4H2H', *p, 0,normal,normal, *(x * 257 for x in c), *uv))
        else:
            payload.extend(struct.pack('<3f3f4B2H', *p, 0,normal,normal, *c, *uv))
    indices = [0,1,2]
    fmt = {5121:'B',5123:'H',5125:'I'}[index_type]
    raw = struct.pack('<3'+fmt, *indices)
    offset = len(payload)
    payload.extend(raw)
    data = {'asset':{'version':'2.0'}, 'buffers':[{'byteLength':len(payload)}],
        'bufferViews':[{'buffer':0,'byteLength':offset,'byteStride':36 if colour16 else 32},
                       {'buffer':0,'byteOffset':offset,'byteLength':len(raw)}],
        'accessors':[
            {'bufferView':0,'componentType':5126,'byteOffset':0,'count':3,'type':'VEC3'},
            {'bufferView':0,'componentType':5126,'byteOffset':12,'count':3,'type':'VEC3'},
            {'bufferView':0,'componentType':5123 if colour16 else 5121,'normalized':True,'byteOffset':24,'count':3,'type':'VEC4'},
            {'bufferView':0,'componentType':5123,'normalized':True,'byteOffset':32 if colour16 else 28,'count':3,'type':'VEC2'},
            {'bufferView':1,'componentType':index_type,'count':3,'type':'SCALAR'}],
        'materials':[{'pbrMetallicRoughness':{'baseColorFactor':[.2,.4,.6,1]}}],
        'meshes':[{'primitives':[{'attributes':{'POSITION':0,'NORMAL':1,'COLOR_0':2,'TEXCOORD_0':3},'indices':4,'material':0}]}],
        'nodes':[{'translation':[4,5,6],'children':[1,2]}, {'mesh':0,'translation':[1,0,0],'scale':[2,3,1]}, {'mesh':0}],
        'scenes':[{'nodes':[0]}]}
    if uv8:
        # UV components are interleaved bytes at offset 28/32, followed by padding.
        stride = 36 if colour16 else 32
        uv_offset = 32 if colour16 else 28
        for row, uv in enumerate(uvs):
            payload[row*stride+uv_offset:row*stride+uv_offset+4] = bytes((*uv, 0, 0))
        data['accessors'][3].update(componentType=5121)
    if defaults:
        data['meshes'][0]['primitives'][0]['attributes'].pop('COLOR_0')
        data['meshes'][0]['primitives'][0]['attributes'].pop('TEXCOORD_0')
    if nonindexed:
        data['meshes'][0]['primitives'][0].pop('indices')
    if rotation:
        data['nodes'][0]['rotation'] = [0,0,math.sqrt(.5),math.sqrt(.5)]
    if use_matrix:
        data['nodes'][1] = {'mesh':0,'matrix':[2,0,0,0,0,3,0,0,0,0,1,0,1,0,0,1]}
    encoded = json.dumps(data,separators=(',',':')).encode()
    encoded += b' ' * (-len(encoded)%4)
    payload += b'\0' * (-len(payload)%4)
    body = struct.pack('<I4s',len(encoded),b'JSON')+encoded+struct.pack('<I4s',len(payload),b'BIN\0')+payload
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)/'numerical.glb'
        path.write_bytes(struct.pack('<4sII',b'glTF',2,len(body)+12)+body)
        proc = subprocess.run([sys.argv[1],str(path),'--json'],text=True,capture_output=True,timeout=5,check=True)
        scene = json.loads(proc.stdout)
    assert len(scene['meshes']) == 1 and [i['id'] for i in scene['items']] == [0,0]
    mesh = scene['meshes'][0]
    assert mesh['uv'] == (not defaults) and mesh['indices'] == indices
    near(mesh['bounds'],[1,2,0,3,4,0])
    for i in range(3):
        near(mesh['vertices'][i],list(positions[i])+[0,1/math.sqrt(2),1/math.sqrt(2)]+([1,1,1] if defaults else [x/255 for x in colours[i][:3]])+([0,0] if defaults else [x/(255 if uv8 else 65535) for x in uvs[i]]))
    if rotation:
        near(scene['items'][0]['matrix'],[0,2,0,0,-3,0,0,0,0,0,1,0,4,6,6,1])
        near(scene['items'][1]['matrix'],[0,1,0,0,-1,0,0,0,0,0,1,0,4,5,6,1])
    else:
        near(scene['items'][0]['matrix'],[2,0,0,0,0,3,0,0,0,0,1,0,5,5,6,1])
        near(scene['items'][1]['matrix'],[1,0,0,0,0,1,0,0,0,0,1,0,4,5,6,1])
    near(scene['items'][0]['tint'],[.2,.4,.6,1])
    normal_matrix = scene['items'][0]['normalMatrix']
    near(normal_matrix, [0,.5,0,-1/3,0,0,0,0,1] if rotation else [.5,0,0,0,1/3,0,0,0,1])
    tilted = mesh['vertices'][0][3:6]
    transformed_normal = [sum(normal_matrix[c*3+r]*tilted[c] for c in range(3)) for r in range(3)]
    magnitude = math.sqrt(sum(v*v for v in transformed_normal))
    transformed_normal = [v/magnitude for v in transformed_normal]
    expected_normal = [-1/math.sqrt(10),0,3/math.sqrt(10)] if rotation else [0,1/math.sqrt(10),3/math.sqrt(10)]
    near(transformed_normal, expected_normal)
    # Check world bounds against an independently derived transform.
    m = scene['items'][0]['matrix']
    transformed = []
    for x in (1,3):
        for y in (2,4):
            for z in (0,):
                transformed.append([m[k]*x + m[4+k]*y + m[8+k]*z + m[12+k] for k in range(3)])
    bounds = [min(p[k] for p in transformed) for k in range(3)] + [max(p[k] for p in transformed) for k in range(3)]
    near(bounds,[-8,8,6,-2,12,6] if rotation else [7,11,6,11,17,6])

for kind in (5121,5123,5125):
    for matrix in (False, True):
        for colour16 in (False, True):
            for rotation in (False, True):
                run(kind,matrix,colour16,rotation)
for defaults, nonindexed in ((True, True), (False, True), (False, False)):
    run(5121,False,False,False,True,defaults,nonindexed)
run(5123,False,extreme_normal=True)
print('Numerical GLB decoding and nested transforms passed')
