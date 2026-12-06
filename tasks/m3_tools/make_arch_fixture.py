#!/usr/bin/env python3
"""Original geometry-only GLB smoke fixture; Python standard library, no external assets."""
import json, math, struct, sys
from pathlib import Path


def main(path):
    positions, normals, uv, indices = [], [], [], []
    for axis in range(3):
        for sign in (-1, 1):
            n, u, v = [0]*3, [0]*3, [0]*3
            n[axis], u[(axis+1)%3], v[(axis+2)%3] = sign, sign, 1
            first = len(positions)
            for a, b in ((0,0),(1,0),(1,1),(0,1)):
                positions.append(tuple(.5*n[i]+(a-.5)*u[i]+(b-.5)*v[i] for i in range(3)))
                normals.append(tuple(n)); uv.append((a,b))
            indices.extend(first+i for i in (0,1,2,0,2,3))
    blobs = [b''.join(struct.pack('<3f',*p) for p in positions),
             b''.join(struct.pack('<3f',*p) for p in normals),
             b''.join(struct.pack('<2f',*p) for p in uv),struct.pack('<36H',*indices)]
    views, binary = [], b''
    for i, blob in enumerate(blobs):
        views.append({'buffer':0,'byteOffset':len(binary),'byteLength':len(blob),'target':34963 if i==3 else 34962})
        binary += blob + b'\0'*(-len(blob)%4)
    accessors = [{'bufferView':0,'componentType':5126,'count':24,'type':'VEC3','min':[-.5]*3,'max':[.5]*3},
                 {'bufferView':1,'componentType':5126,'count':24,'type':'VEC3'},
                 {'bufferView':2,'componentType':5126,'count':24,'type':'VEC2'},
                 {'bufferView':3,'componentType':5123,'count':36,'type':'SCALAR'}]
    nodes = [{'name':'Arch assembly','children':[]}]
    def block(name,t,s,angle=0):
        nodes[0]['children'].append(len(nodes))
        nodes.append({'name':name,'mesh':0,'translation':t,'scale':s,'rotation':[0,0,math.sin(angle/2),math.cos(angle/2)]})
    for side in (-1,1):
        block('Foundation',[side*1.5,.23,0],[1,.46,1.15])
        for i in range(4):
            block('Column stone',[side*1.5,.72+i*.50,0],[.70,.46,.83])
    for i in range(9):
        a=math.pi*i/8
        block('Arch stone',[1.5*math.cos(a),2.47+1.5*math.sin(a),0],[.66,.53,.82],a-math.pi/2)
    gltf={'asset':{'version':'2.0','generator':'Painter Engine original arch fixture'},'scene':0,'scenes':[{'nodes':[0]}],
          'nodes':nodes,'meshes':[{'name':'Shared stone block','primitives':[{'attributes':{'POSITION':0,'NORMAL':1,'TEXCOORD_0':2},'indices':3,'material':0,'mode':4}]}],
          'materials':[{'name':'Stone','pbrMetallicRoughness':{'baseColorFactor':[.48,.42,.33,1],'metallicFactor':0,'roughnessFactor':1}}],
          'buffers':[{'byteLength':len(binary)}],'bufferViews':views,'accessors':accessors}
    j=json.dumps(gltf,separators=(',',':')).encode(); j+=b' '*(-len(j)%4)
    payload=struct.pack('<I4s',len(j),b'JSON')+j+struct.pack('<I4s',len(binary),b'BIN\0')+binary
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(struct.pack('<4sII',b'glTF',2,12+len(payload))+payload)
    print(f'{path}: 1 unique mesh, {len(nodes)-1} instances, 24 vertices, 36 indices')

if __name__=='__main__':
    main(Path(sys.argv[1] if len(sys.argv)>1 else 'assets/demo/ruined_arch.glb'))
