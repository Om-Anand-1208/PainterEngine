import unittest, tempfile, io, json
from pathlib import Path
import numpy as np
from leaf_surface import leaf,painted_texture,generate
from mesh_v6 import Geometry
from replace_texture import replace
from compose import unpack
from audit_scene import audit
class Tests(unittest.TestCase):
    def test_leaf(self):
        g=Geometry();leaf(g,(0,0,0),.4,1,.2,.3,.15,8)
        p=np.array(g.pos);n=np.array(g.norm);t=np.array(g.idx).reshape(-1,3);uv=np.array(g.uv)
        self.assertEqual(len(p),45);self.assertEqual(len(t),64)
        self.assertTrue(np.allclose(np.linalg.norm(n,axis=1),1))
        self.assertTrue(np.all(n[:,1]>0))
        cross=np.cross(p[t[:,1]]-p[t[:,0]],p[t[:,2]]-p[t[:,0]])
        self.assertTrue(np.all(np.linalg.norm(cross,axis=1)>1e-8))
        self.assertTrue(np.all((cross*n[t[:,0]]).sum(1)>0))
        self.assertTrue(np.all(np.diff(uv.reshape(9,5,2)[:,0,1])<0))
        self.assertEqual(len(np.unique(uv,axis=0)),len(uv))
    def test_texture(self):
        for k in ('broadleaf','fern','flower'):
            a=np.array(painted_texture(k));b=np.array(painted_texture(k))
            self.assertTrue(np.array_equal(a,b));self.assertTrue(np.all(a[:,:,3]==255))
            self.assertGreater(len(np.unique(a[:,:,:3].reshape(-1,3),axis=0)),100)
    def test_replace(self):
        with tempfile.TemporaryDirectory() as x:
            p=Path(x);generate(p);b=(p/'leaf-controls.glb').read_bytes()
            original,raw=unpack(b)
            c=replace(b,'broadleaf',(p/'fern.png').read_bytes());new,raw2=unpack(c)
            self.assertEqual(original['nodes'],new['nodes'])
            self.assertEqual(original['accessors'],new['accessors'])
            self.assertEqual(original['meshes'][1:],new['meshes'][1:])
            self.assertEqual(raw2[:original['buffers'][0]['byteLength']],raw[:original['buffers'][0]['byteLength']])
            self.assertEqual(new['materials'][-1]['alphaMode'],'MASK')
            self.assertEqual(audit(b)['triangles'],audit(c)['triangles'])
            self.assertEqual(audit(b)['draw_items'],3)
            self.assertEqual(audit(c)['draw_items'],3)
            self.assertEqual(audit(b)['triangles'],960)
            with self.assertRaises(ValueError):replace(b,'missing',(p/'fern.png').read_bytes())
            with self.assertRaises(ValueError):replace(b,'m8b_water_surface',(p/'fern.png').read_bytes())
    def test_previous_addon(self):
        b=(Path(__file__).parent.parent/'r5_pipeline_evidence'/'old-addon-control.glb').read_bytes()
        a=audit(b);self.assertEqual(a['draw_items'],7);self.assertEqual(a['triangles'],10013)
if __name__=='__main__':unittest.main()
