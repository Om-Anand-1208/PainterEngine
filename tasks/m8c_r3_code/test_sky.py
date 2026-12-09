import unittest
import numpy as np
from sky_mapping import uv,direction
class Tests(unittest.TestCase):
 def test_cardinals(self):
  self.assertTrue(np.allclose(uv([[1,0,0],[0,0,1],[0,0,-1]]),[[.5,.5],[.75,.5],[.25,.5]]))
  self.assertTrue(np.allclose(uv([[0,1,0],[0,-1,0]])[:,1],[0,1]))
 def test_roundtrip(self):
  d=np.random.default_rng(10).normal(size=(1000,3));d/=np.linalg.norm(d,axis=-1,keepdims=True);u,v=uv(d).T
  self.assertTrue(np.allclose(d,direction(u,v),atol=1e-12))
 def test_seam(self):
  a,b=uv([[-1,0,1e-5],[-1,0,-1e-5]])[:,0];self.assertLess(min(abs(a-b),1-abs(a-b)),1e-5)
 def test_bad(self):
  with self.assertRaises(ValueError):uv([0,0,0])
if __name__=='__main__':unittest.main()
