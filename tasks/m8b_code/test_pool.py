from pathlib import Path
import tempfile,json,hashlib,numpy as np
from generate_pool import generate
from cpu_preview import read_glb
with tempfile.TemporaryDirectory() as a,tempfile.TemporaryDirectory() as b:
    a,b=Path(a),Path(b);assert generate(a)==generate(b)
    items,mats=read_glb(a/'pool-courtyard.glb')
    for (p,n,uv,idx,mat),t in items:
        assert np.isfinite(p).all() and np.isfinite(n).all() and np.isfinite(uv).all()
        assert idx.min()>=0 and idx.max()<len(p)
        q=p[idx];cross=np.cross(q[:,1]-q[:,0],q[:,2]-q[:,0]);assert np.min(np.linalg.norm(cross,axis=1))>1e-8
        assert np.min(np.sum(cross*n[idx[:,0]],axis=1))>0
    assert len(items)==json.loads((a/'pool-metadata.json').read_text())['draw_items']
print('PASS deterministic GLB, finite attributes, normals, indices, triangle winding')
