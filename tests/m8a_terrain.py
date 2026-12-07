import sys, tempfile
from pathlib import Path
import numpy as np
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools/assets'))
from generate_m8a_terrain import generate, height, terrain_mesh, unpack

source=Path(sys.argv[1])
g=terrain_mesh()
p=np.asarray(g.pos); n=np.asarray(g.norm); idx=np.asarray(g.idx).reshape(-1,3)
assert len(p)==4225 and len(idx)==8192
assert np.isfinite(p).all() and np.allclose(np.linalg.norm(n,axis=1),1)
assert np.all(np.sum(np.cross(p[idx[:,1]]-p[idx[:,0]],p[idx[:,2]]-p[idx[:,0]])*n[idx[:,0]],axis=1)>0)
assert np.all(height(np.array([-5,0,5]),np.array([-5,0,5]))==-.145)
with tempfile.TemporaryDirectory() as a, tempfile.TemporaryDirectory() as b:
    a,b=Path(a),Path(b);generate(a,source);generate(b,source)
    for f in a.iterdir(): assert f.read_bytes()==(b/f.name).read_bytes()
    old,_=unpack(source.read_bytes()); new,_=unpack((a/'valley-courtyard.glb').read_bytes())
    assert new['nodes'][:len(old['nodes'])]==old['nodes']
    assert len(new['nodes'])==len(old['nodes'])+11
    for node in new['nodes'][-10:]:
        x,y,z=node['translation']; assert abs(y-float(height(x,z)))<1e-6
print('PASS: deterministic terrain, source node preservation, winding, plaza and grove contact')
