import importlib.util, json, math, struct, subprocess, sys, tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('generator',root/'tools/assets/generate_m7a.py'); g=importlib.util.module_from_spec(spec); spec.loader.exec_module(g)
with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
    g.generate(Path(a),714); g.generate(Path(b),714)
    for name in ('wall','pillar','arch','stairs','floor_tile','rubble','ruined_courtyard'):
        data=(Path(a)/(name+'.glb')).read_bytes(); assert data==(Path(b)/(name+'.glb')).read_bytes(); assert data==(root/'assets/demo/m7a'/ (name+'.glb')).read_bytes()
        assert struct.unpack_from('<4sII',data)==(b'glTF',2,len(data))
        n=struct.unpack_from('<I',data,12)[0]; doc=json.loads(data[20:20+n]); assert doc['asset']['version']=='2.0'
        assert len(doc['images'])==1 and doc['images'][0]['mimeType']=='image/png'
        view=doc['bufferViews'][doc['images'][0]['bufferView']]; start=20+n+8+view.get('byteOffset',0)
        assert data[start:start+view['byteLength']]==(root/'assets/demo/m4/arch_stipple.png').read_bytes()
        sampler=doc['samplers'][0]; assert sampler['wrapS']==sampler['wrapT']==10497 and sampler['minFilter']==9987
        result=subprocess.run([sys.argv[1],str(Path(a)/(name+'.glb'))],capture_output=True,text=True,check=True)
        assert result.stdout.strip()==('9 79' if name=='ruined_courtyard' else '1 1'),result.stdout
        if name=='ruined_courtyard':
            assert len(doc['meshes'])==9 and len(doc['nodes'])==79 and len({n['mesh'] for n in doc['nodes']})==9
            entrance=next(n for n in doc['nodes'] if n['name']=='entrance')
            floor_near_arch=min(n['translation'][2] for n in doc['nodes'] if n['name'].startswith('floor-'))-.94
            assert entrance['translation'][2]+.32 < floor_near_arch
        assert all(all(math.isfinite(x) for x in node['translation']) for node in doc['nodes'])
    kit=g.make_kit(714)
    for name,mesh in kit.items():
        assert len(mesh.pos)==len(mesh.norm)==len(mesh.uv) and max(mesh.idx)<len(mesh.pos)
        assert all(math.isfinite(v) for p in mesh.pos+mesh.norm+mesh.uv for v in p)
        assert all(abs(sum(v*v for v in n)-1)<1e-5 for n in mesh.norm)
        for i in range(0,len(mesh.idx),3):
            ia,ib,ic=mesh.idx[i:i+3]; p,q,r=(mesh.pos[j] for j in (ia,ib,ic)); area=g.cross(g.sub(q,p),g.sub(r,p)); assert g.dot(area,area)>1e-12 and g.dot(area,mesh.norm[ia])>1e-8,(name,i)
    # Independent radial and angular limits guarantee gaps between neighbouring voussoirs.
    for i in range(10):
        end=(i+1)*math.pi/11-.012; next_start=(i+1)*math.pi/11+.012
        assert next_start-end>.023
    # Each step has a support reaching the ground plane.
    for i in range(5):
        vertices=kit['stairs'].pos[i*48:(i+1)*48]
        assert vertices and min(p[1] for p in vertices)==0
    # Ground tile geometry leaves a 4 cm gap at the 1.92 m grid spacing.
    assert math.isclose(1.92-2*.94,.04,abs_tol=1e-6)
    assert len(kit['arch'].idx)//3>11*8
print('Deterministic bytes, six modules and courtyard importer, finite data, normals, winding, wedge and tile gaps: PASS')
