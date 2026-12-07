import tempfile,sys,math
from pathlib import Path
import numpy as np
from terrain import terrain_mesh,height,ground_image,merge,unpack,generate
from cpu_preview import read_glb
from preview import clip_triangle,fog

def main(src):
    g=terrain_mesh();p=np.array(g.pos);n=np.array(g.norm);idx=np.array(g.idx).reshape(-1,3)
    assert len(p)==4225 and len(idx)==8192 and np.isfinite(p).all() and np.max(np.abs(np.linalg.norm(n,axis=1)-1))<1e-9
    cross=np.cross(p[idx[:,1]]-p[idx[:,0]],p[idx[:,2]]-p[idx[:,0]]);assert np.all(np.sum(cross*n[idx[:,0]],axis=1)>0)
    assert np.all(height(np.array([-5,0,5]),np.array([-5,0,5]))==-.145)
    assert np.array_equal(np.asarray(ground_image(801)),np.asarray(ground_image(801)))
    with tempfile.TemporaryDirectory() as a,tempfile.TemporaryDirectory() as b:
        a,b=Path(a),Path(b);generate(a,src);generate(b,src)
        for f in a.iterdir():assert f.read_bytes()==(b/f.name).read_bytes()
        old,oldraw=unpack(src.read_bytes());new,raw=unpack((a/'valley-courtyard.glb').read_bytes());assert raw[:len(oldraw.rstrip(b'\0'))]==oldraw.rstrip(b'\0')
        assert new['nodes'][:len(old['nodes'])]==old['nodes'] and len(new['nodes'])==len(old['nodes'])+1
        before,bm=read_glb(src);after,am=read_glb(a/'valley-courtyard.glb');assert len(after)==len(before)+1
        for (v,t),(v2,t2) in zip(before,after):
            for x,y in zip(v[:4],v2[:4]):assert np.array_equal(x,y)
            assert v[4]==v2[4] and np.array_equal(t,t2)
        for (x,m),(y,m2) in zip(bm,am):assert np.array_equal(x,y) and m==m2
    t=np.array([[0.,0.,.1],[1.,0.,1.],[0.,1.,1.]]);c=clip_triangle(t);assert len(c)==2 and min(np.min(x[:,2]) for x in c)>=.25-1e-9
    print('PASS: terrain bounds, winding, unit normals, deterministic materials and GLB, decoded source scene identity, near clipping')
if __name__=='__main__':main(Path(sys.argv[1]))
