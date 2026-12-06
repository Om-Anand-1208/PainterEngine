import json
import struct
import subprocess
import sys
import tempfile
from copy import deepcopy
from pathlib import Path

binary = Path(sys.argv[2]).read_bytes()
json_size, = struct.unpack_from('<I', binary, 12)
base = json.loads(binary[20:20 + json_size])
rest = binary[20 + json_size:]

diagnostics = {
    'duplicate-child':'Invalid GLB', 'unsupported-attribute':'Unsupported vertex attribute',
    'zero-normal':'Unsupported or invalid accessor', 'cycle':'Invalid GLB', 'invalid-scene':'Invalid GLB',
    'node-cap':'Node limit exceeded', 'depth-cap':'Invalid node hierarchy', 'nonfinite-matrix':'Nonfinite transform',
    'nonfinite-tint':'Invalid or transparent material', 'overflow-accessor':'Misaligned accessor',
    'external':'External buffers or required extensions unsupported', 'extension':'External buffers or required extensions unsupported',
    'missing-normals':'POSITION and NORMAL required', 'topology':'Unsupported primitive',
    'singular':'Singular, negative or extreme transform unsupported', 'negative':'Singular, negative or extreme transform unsupported',
    'empty':'Scene contains no drawable meshes', 'bad-quaternion':'Invalid rotation quaternion',
    'normal-format':'POSITION and NORMAL must be matching float VEC3', 'uv-format':'Invalid UV',
    'misaligned':'Misaligned accessor', 'stride':'Misaligned accessor', 'bad-colour':'Invalid or transparent material',
    'instance-cap':'Expanded scene work limit exceeded', 'vertex-cap':'Accessor exceeds its buffer view',
    'index-cap':'Unsupported or invalid accessor', 'count-cap':'Unsupported or invalid accessor',
    'offset':'Misaligned accessor', 'duplicate-attribute':'Duplicate vertex attribute',
    'truncated':'Invalid GLB', 'magic':'Invalid GLB', 'version':'Invalid GLB', 'length':'Invalid GLB',
    'chunk':'Invalid GLB', 'invalid-index':'glTF validation failed', 'nonfinite':'Invalid vertex',
    'nonfinite-uv':'Invalid UV value', 'zero-normal-value':'Invalid normal', 'degenerate':'Degenerate or invalid triangle',
    'nonfinite-normal':'Invalid vertex', 'extreme-position':'Position exceeds range',
}

def reject(name, mutate, message=None):
    data = deepcopy(base)
    mutate(data)
    chunk = json.dumps(data, separators=(',', ':')).encode()
    chunk += b' ' * (-len(chunk) % 4)
    body = struct.pack('<I4s', len(chunk), b'JSON') + chunk + rest
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / (name + '.glb')
        path.write_bytes(struct.pack('<4sII', b'glTF', 2, 12 + len(body)) + body)
        result = subprocess.run([sys.argv[1], str(path)], capture_output=True, text=True, timeout=5)
        if result.returncode != 1 or str(path) not in result.stderr or (message or diagnostics[name]) not in result.stderr:
            raise AssertionError((name, result.returncode, result.stdout, result.stderr))

reject('duplicate-child', lambda d: d['nodes'][0]['children'].append(d['nodes'][0]['children'][0]))
reject('unsupported-attribute', lambda d: d['meshes'][0]['primitives'][0]['attributes'].update(JOINTS_0=0))
reject('zero-normal', lambda d: d['accessors'][1].update(count=0))
reject('cycle', lambda d: d['nodes'][1].update(children=[0]))
reject('invalid-scene', lambda d: d.update(scene=999))
reject('node-cap', lambda d: d.update(nodes=d['nodes'] + [{}]*10001))
reject('depth-cap', lambda d: d.update(nodes=[{'children':[i+1]} for i in range(130)] + [{'mesh':0}], scenes=[{'nodes':[0]}]))
reject('nonfinite-matrix', lambda d: d['nodes'][1].update(matrix=[1,0,0,0,0,1,0,0,0,0,1,0,1e39,0,0,1]))
reject('nonfinite-tint', lambda d: d['materials'][0]['pbrMetallicRoughness'].update(baseColorFactor=[1e39,0,0,1]))
reject('overflow-accessor', lambda d: d['accessors'][0].update(byteOffset=18446744073709551615))
reject('external', lambda d: d['buffers'][0].update(uri='outside.bin'))
reject('extension', lambda d: d.update(extensionsRequired=['BAD_required']))
reject('missing-normals', lambda d: d['meshes'][0]['primitives'][0]['attributes'].pop('NORMAL'))
reject('topology', lambda d: d['meshes'][0]['primitives'][0].update(mode=1))
reject('singular', lambda d: d['nodes'][1].update(scale=[0, 1, 1]))
reject('negative', lambda d: d['nodes'][1].update(scale=[-1, 1, 1]))
reject('empty', lambda d: d['scenes'][0].update(nodes=[]))
reject('bad-quaternion', lambda d: d['nodes'][1].update(rotation=[0,0,0,0]))
reject('normal-format', lambda d: d['accessors'][1].update(componentType=5123))
reject('normal-format', lambda d: d['accessors'][1].update(normalized=True))
reject('normal-format', lambda d: d['accessors'][0].update(normalized=True))
reject('singular', lambda d: d['nodes'][1].update(scale=[1e20, 1e20, 1e20]))
reject('uv-format', lambda d: d['accessors'][2].update(componentType=5123))
reject('misaligned', lambda d: d['accessors'][0].update(byteOffset=1))
reject('stride', lambda d: d['bufferViews'][0].update(byteStride=5))
reject('bad-colour', lambda d: d['materials'][0]['pbrMetallicRoughness'].update(baseColorFactor=[1.5,0,0,1]))
reject('instance-cap', lambda d: d['meshes'][0].update(primitives=d['meshes'][0]['primitives'] * 10001), 'Expanded scene work limit exceeded')
reject('vertex-cap', lambda d: d['accessors'][0].update(count=1000001))
reject('index-cap', lambda d: d['accessors'][3].update(count=3000001))
reject('count-cap', lambda d: d['accessors'][0].update(count=3000001))
reject('offset', lambda d: d['accessors'][0].update(byteOffset=999999))

def reject_binary(name, payload, message=None):
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / (name + '.glb')
        path.write_bytes(payload)
        result = subprocess.run([sys.argv[1], str(path)], capture_output=True, text=True, timeout=5)
        if result.returncode != 1 or str(path) not in result.stderr or (message or diagnostics[name]) not in result.stderr:
            raise AssertionError((name, result.returncode, result.stdout, result.stderr))

json_raw=binary[20:20+json_size].rstrip(b' ')
needle=b'"POSITION":0'
assert needle in json_raw
modified=json_raw.replace(needle,needle+b',"POSITION":0',1)
modified+=b' '*(-len(modified)%4)
body=struct.pack('<I4s',len(modified),b'JSON')+modified+rest
duplicate=struct.pack('<4sII',b'glTF',2,len(body)+12)+body
reject_binary('duplicate-attribute',duplicate,'Duplicate vertex attribute')
reject_binary('truncated', binary[:32])
bad = bytearray(binary)
bad[:4] = b'BAD!'
reject_binary('magic', bad)
bad = bytearray(binary)
struct.pack_into('<I', bad, 4, 1)
reject_binary('version', bad)
bad = bytearray(binary)
struct.pack_into('<I', bad, 8, len(bad)+500)
reject_binary('length', bad)
bad = bytearray(binary)
bad[16:20] = b'junk'
reject_binary('chunk', bad)
start = 20 + json_size + 8
bad = bytearray(binary)
struct.pack_into('<H', bad, start + 768, 65535)
reject_binary('invalid-index', bad)
bad = bytearray(binary)
struct.pack_into('<f', bad, start, float('nan'))
reject_binary('nonfinite', bad)
bad = bytearray(binary)
struct.pack_into('<f', bad, start + 576, float('inf'))
reject_binary('nonfinite-uv', bad)
bad = bytearray(binary)
bad[start+288:start+300] = struct.pack('<3f',0,0,0)
reject_binary('zero-normal-value', bad)
bad = bytearray(binary)
bad[start+12:start+24] = bad[start:start+12]
reject_binary('degenerate', bad)
bad = bytearray(binary)
struct.pack_into('<f', bad, start+288, float('nan'))
reject_binary('nonfinite-normal', bad)
bad = bytearray(binary)
struct.pack_into('<f', bad, start, 3.4e38)
reject_binary('extreme-position', bad)
print('Malformed asset checks passed')
