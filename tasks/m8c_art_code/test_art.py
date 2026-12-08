import tempfile,unittest,io
from pathlib import Path
import numpy as np
from PIL import Image
from hero_panel import build
from cpu_preview import read_glb
from retexture_glb import parse,replace
class Art(unittest.TestCase):
    def test_material_and_mesh(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);a=build(p/'a',256);b=build(p/'b',256);self.assertEqual(a,b)
            items=[]
            for kind in ('control','neutral','micro'):
                g,m=read_glb(p/'a'/('hero-'+kind+'.glb'));items.append(g)
                self.assertEqual(len(g),2);self.assertEqual(sum(len(x[0][3]) for x in g),a['triangles'])
                for (pos,n,uv,idx,_),t in g:
                    self.assertTrue(np.isfinite(pos).all() and np.isfinite(uv).all());self.assertTrue(np.allclose(np.linalg.norm(n,axis=1),1,atol=1e-5))
                    self.assertTrue(idx.min()>=0 and idx.max()<len(pos));v=np.cross(pos[idx[:,1]]-pos[idx[:,0]],pos[idx[:,2]]-pos[idx[:,0]])
                    self.assertTrue(np.all(np.linalg.norm(v,axis=1)>1e-9));self.assertTrue(np.all((v*n[idx[:,0]]).sum(1)>0))
            for g in items[1:]:
                for (x,t),(y,u) in zip(items[0],g):
                    for q,r in zip(x[:4],y[:4]):np.testing.assert_array_equal(q,r)
                    np.testing.assert_array_equal(t,u)
            original=(p/'a/hero-control.glb').read_bytes();png=(p/'a/relief-micro.png').read_bytes();new=replace(original,'relief',png);d0,b0=parse(original);d1,b1=parse(new)
            self.assertEqual(d0['meshes'],d1['meshes']);self.assertEqual(d0['accessors'],d1['accessors']);self.assertTrue(b1.startswith(b0));self.assertEqual(d0['materials'][0],d1['materials'][0]);self.assertNotEqual(d0['materials'][1],d1['materials'][1])
            with self.assertRaises(ValueError):replace(original,'missing',png)
            f=io.BytesIO();Image.new('RGBA',(4,4),(1,2,3,0)).save(f,format='PNG')
            with self.assertRaises(ValueError):replace(original,'relief',f.getvalue())
if __name__=='__main__':unittest.main()
