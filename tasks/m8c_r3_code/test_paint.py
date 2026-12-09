import unittest,tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from paint_material import *
class Test(unittest.TestCase):
 def test_window(self):
  a=np.arange(30,dtype=np.float32).reshape(5,6);b=window_mean(a,2,1)
  self.assertAlmostEqual(b[0,0],np.mean(a[np.ix_([3,4,0,1,2],[5,0,1])]),places=5)
 def test_constant(self):
  a=np.ones((32,32,3),np.float32)*.4
  self.assertTrue(np.allclose(quadrant(a,4,4),a,atol=1e-6))
 def test_shift(self):
  a=np.random.default_rng(11).random((48,48,3),dtype=np.float32)
  self.assertTrue(np.allclose(quadrant(np.roll(a,(7,-4),(0,1)),4,4),np.roll(quadrant(a,4,4),(7,-4),(0,1)),atol=2e-5))
 def test_edge(self):
  a=np.zeros((64,64,3),np.float32);a[:,32:]=1;b=quadrant(a,6,6)
  self.assertTrue(np.allclose(b[:,31],0));self.assertTrue(np.allclose(b[:,32],1))
 def test_noise_and_identity(self):
  rng=np.random.default_rng(4);a=np.clip(.6+.04*rng.normal(size=(128,128,3)),0,1).astype(np.float32)
  r,b=process(a);self.assertLess(metrics(b)['high_frequency_rms'],metrics(r)['high_frequency_rms']);self.assertTrue(np.allclose(process(a,strength=0)[1],a,atol=1e-6));self.assertTrue(np.array_equal(b,process(a)[1]))
 def test_invalid(self):
  with self.assertRaises(ValueError):process(np.zeros((16,16,3)),strength=2)
  with tempfile.TemporaryDirectory() as t:
   p=Path(t)/'mask.png';Image.new('RGBA',(32,32),(1,2,3,100)).save(p)
   with self.assertRaises(ValueError):load(p)
 def test_output(self):
  with tempfile.TemporaryDirectory() as t:
   p=Path(t);Image.new('RGB',(32,32),(150,100,50)).save(p/'in.png');d=run(p/'in.png',p/'out','wood',1.,1.);self.assertEqual(d,run(p/'in.png',p/'out','wood',1.,1.));
   with Image.open(p/'out/abstract.png') as im:self.assertEqual(im.mode,'RGB')
if __name__=='__main__':unittest.main()
