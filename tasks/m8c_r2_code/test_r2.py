import unittest, tempfile, json, struct
from pathlib import Path
import numpy as np
from foliage_normals import build, export, volume_normal
from art_math import *
from prepare_shadow import generate,ANCHOR,RETURN
class Tests(unittest.TestCase):
    def test_normals(self):
        a,b=build();c,d=build()
        self.assertEqual(a.pos,b.pos);self.assertEqual(a.idx,b.idx);self.assertEqual(a.uv,b.uv)
        self.assertEqual(b.pos,d.pos);self.assertEqual(b.norm,d.norm)
        self.assertTrue(np.allclose(np.linalg.norm(b.norm,axis=1),1))
        self.assertFalse(np.allclose(a.norm,b.norm))
        self.assertTrue(np.allclose(volume_normal([2,1,0],[0,0,0],[2,1,1]),np.array([.5,1,0])/np.hypot(.5,1)))
    def test_export(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t);export(p);first=(p/'foliage-volume.glb').read_bytes();export(p)
            self.assertEqual(first,(p/'foliage-volume.glb').read_bytes())
            self.assertEqual(first[:4],b'glTF');n=struct.unpack_from('<I',first,12)[0]
            j=json.loads(first[20:20+n]);self.assertEqual(j['materials'][0]['alphaMode'],'MASK')
            self.assertEqual(j['accessors'][3]['count'],960)
    def test_pcf(self):
        d=np.array([[.25,.75],[.25,.75]])
        self.assertAlmostEqual(pcf4(d,[.5,.5],.5),.5)
        self.assertEqual(pcf4(d,[.25,.5],.5),0)
        self.assertEqual(pcf4(d,[.75,.5],.5),1)
        self.assertEqual(pcf4(d,[0,0],.25),1)
        self.assertEqual(pcf4(d,[1,1],.8),0)
    def test_palettes(self):
        for p in PALETTES:
            a=lit([.8,.6,.4],1,0,p);b=lit([.8,.6,.4],1,1,p)
            self.assertTrue(np.all(a<=b));self.assertTrue(np.all((b>=0)&(b<=1)))
        x=np.linspace(0,1,100);self.assertTrue(np.allclose(linear_to_srgb(srgb_to_linear(x)),x))
    def test_shader(self):
        s=ANCHOR+'\n'+RETURN+'\n}'
        result=generate(s,'float artPcf4(vec2 a,float b){return 1.0;}')
        self.assertIn('constant_id = 4',result);self.assertIn(RETURN,result)
        with self.assertRaises(ValueError):generate(s+s,'')
if __name__=='__main__':unittest.main()
