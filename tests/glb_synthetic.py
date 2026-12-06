import copy
import json
import math
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

original = Path(sys.argv[2]).read_bytes()
json_length = struct.unpack_from('<I', original, 12)[0]
base = json.loads(original[20:20 + json_length])
rest = original[20 + json_length:]
bin_length = struct.unpack_from('<I', rest, 0)[0]
payload = rest[8:8 + bin_length]

def check(name, transform, expected):
    data = copy.deepcopy(base)
    content = bytearray(payload)
    transform(data, content)
    data['buffers'][0]['byteLength'] = len(content)
    chunk = json.dumps(data, separators=(',', ':')).encode()
    chunk += b' ' * (-len(chunk) % 4)
    content += b'\0' * (-len(content) % 4)
    body = struct.pack('<I4s', len(chunk), b'JSON') + chunk + struct.pack('<I4s', len(content), b'BIN\0') + content
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / (name + '.glb')
        path.write_bytes(struct.pack('<4sII', b'glTF', 2, 12 + len(body)) + body)
        result = subprocess.run([sys.argv[1], str(path)], capture_output=True, text=True, timeout=5)
        if result.returncode != 0 or result.stdout.strip() != expected:
            raise AssertionError((name, result.returncode, result.stdout, result.stderr))
        if name == 'multi':
            details = subprocess.run([sys.argv[1], str(path), '--json'], capture_output=True, text=True, timeout=5, check=True)
            scene = json.loads(details.stdout)
            assert [item['id'] for item in scene['items']] == [v for _ in range(19) for v in (0,1)]
            first, second = scene['meshes']
            assert first['bounds'] == [-.5,-.5,-.5,.5,.5,.5]
            assert second['bounds'] == [1.5,-.5,-.5,2.5,.5,.5]
            expected_indices = list(struct.unpack_from('<36H', payload, 768))
            assert first['indices'] == second['indices'] == expected_indices
            for i, (a, b) in enumerate(zip(first['vertices'], second['vertices'])):
                p = list(struct.unpack_from('<3f', payload, i*12))
                n = list(struct.unpack_from('<3f', payload, 288+i*12))
                uv = list(struct.unpack_from('<2f', payload, 576+i*8))
                length = math.sqrt(sum(v*v for v in n))
                expected = p + [v/length for v in n] + [1,1,1] + uv
                shifted = [p[0]+2, p[1], p[2]] + expected[3:]
                assert len(a) == len(b) == len(expected) == 11
                assert all(math.isclose(x,y,abs_tol=2e-6) for x,y in zip(a,expected))
                assert all(math.isclose(x,y,abs_tol=2e-6) for x,y in zip(b,shifted))

def add_view(data, content, raw, target=34962, stride=None):
    while len(content) % 4:
        content.append(0)
    offset = len(content)
    content.extend(raw)
    view = {'buffer': 0, 'byteOffset': offset, 'byteLength': len(raw), 'target': target}
    if stride: view['byteStride'] = stride
    data['bufferViews'].append(view)
    return len(data['bufferViews']) - 1

def multi(data, content):
    primitive = copy.deepcopy(data['meshes'][0]['primitives'][0])
    coords = list(struct.unpack('<72f', bytes(content[:288])))
    for i in range(0, len(coords), 3):
        coords[i] += 2
    view = add_view(data, content, struct.pack('<72f', *coords))
    accessor = copy.deepcopy(data['accessors'][0])
    accessor.update(bufferView=view, min=[1.5,-.5,-.5], max=[2.5,.5,.5])
    data['accessors'].append(accessor)
    primitive['attributes']['POSITION'] = len(data['accessors'])-1
    data['meshes'][0]['primitives'].append(primitive)

def nonindexed(data, content):
    primitive = data['meshes'][0]['primitives'][0]
    primitive.pop('indices')
    primitive['attributes'].pop('TEXCOORD_0')

def index_type(kind):
    def apply(data, content):
        old = struct.unpack('<36H', bytes(content[768:840]))
        form = {5121:'B',5123:'H',5125:'I'}[kind]
        index = add_view(data, content, struct.pack('<36' + form, *old), 34963)
        data['accessors'][3].update(bufferView=index, componentType=kind)
    return apply

def normalised(data, content):
    view = add_view(data, content, bytes([255,128,0,255] * 24))
    data['accessors'].append({'bufferView':view,'componentType':5121,'normalized':True,'count':24,'type':'VEC4'})
    data['meshes'][0]['primitives'][0]['attributes']['COLOR_0'] = len(data['accessors']) - 1

def interleaved(data, content):
    original_positions = bytes(content[:288])
    raw = b''.join(b'ABCD' + original_positions[i:i+12] for i in range(0,288,12))
    view = add_view(data, content, raw, stride=16)
    data['accessors'][0].update(bufferView=view, byteOffset=4)

def matrix(data, content):
    node = data['nodes'][1]
    node.pop('translation')
    node.pop('rotation')
    node.pop('scale')
    node['matrix'] = [1,0,0,0,0,1,0,0,0,0,1,0,-1.5,.23,0,1]

check('multi', multi, '2 38')
check('nonindexed', nonindexed, '1 19')
for kind in (5121,5123,5125): check('index' + str(kind), index_type(kind), '1 19')
check('colour', normalised, '1 19')
check('interleaved', interleaved, '1 19')
check('matrix', matrix, '1 19')

# Independent geometry rather than a mutation of the supplied arch.
def independent():
    vertices = [
        (0.,0.,0., 0.,0.,1., 1.,0.,0.,1.),
        (1.,0.,0., 0.,0.,1., 0.,1.,0.,1.),
        (0.,1.,0., 0.,0.,1., 0.,0.,1.,1.),
    ]
    raw = b''.join(struct.pack('<10f', *v) for v in vertices)
    data = {
        'asset': {'version':'2.0'},
        'buffers':[{'byteLength':len(raw)}],
        'bufferViews':[{'buffer':0,'byteLength':len(raw),'byteStride':40}],
        'accessors':[
            {'bufferView':0,'componentType':5126,'byteOffset':0,'count':3,'type':'VEC3'},
            {'bufferView':0,'componentType':5126,'byteOffset':12,'count':3,'type':'VEC3'},
            {'bufferView':0,'componentType':5126,'byteOffset':24,'count':3,'type':'VEC4'},
        ],
        'meshes':[{'primitives':[{'attributes':{'POSITION':0,'NORMAL':1,'COLOR_0':2}}]}],
        'nodes':[{'mesh':0}], 'scenes':[{'nodes':[0]}]
    }
    chunk = json.dumps(data,separators=(',',':')).encode()
    chunk += b' ' * (-len(chunk) % 4)
    body = struct.pack('<I4s',len(chunk),b'JSON') + chunk + struct.pack('<I4s',len(raw),b'BIN\0') + raw
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory)/'independent.glb'
        path.write_bytes(struct.pack('<4sII',b'glTF',2,12+len(body))+body)
        result = subprocess.run([sys.argv[1],str(path),'--details'],capture_output=True,text=True,timeout=5)
        if result.returncode or result.stdout.strip() != '0 0 0 1 0 0 0 0 0 0 0':
            raise AssertionError((result.returncode,result.stdout,result.stderr))
        data['accessors'][2]['normalized'] = True
        chunk = json.dumps(data,separators=(',',':')).encode()
        chunk += b' ' * (-len(chunk) % 4)
        body = struct.pack('<I4s',len(chunk),b'JSON') + chunk + struct.pack('<I4s',len(raw),b'BIN\0') + raw
        path.write_bytes(struct.pack('<4sII',b'glTF',2,12+len(body))+body)
        result = subprocess.run([sys.argv[1],str(path)],capture_output=True,text=True,timeout=5)
        assert result.returncode == 1 and 'Invalid colour' in result.stderr, (result.returncode,result.stderr)

independent()
print('Synthetic GLB cases passed')
