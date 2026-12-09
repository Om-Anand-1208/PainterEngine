import unittest,math
from planting import layout,RUINS
from lake_profile import radius,mesh_height
class Test(unittest.TestCase):
    def test_layout(self):
        a=layout();self.assertEqual(a,layout());self.assertNotEqual(a,layout(8402))
        self.assertEqual(len(a['trees']),27);self.assertEqual(len(a['understory']),48)
        for p in a['trees']+a['understory']:
            self.assertGreater(radius(p['x'],p['z']),1.27)
            self.assertAlmostEqual(p['y'],mesh_height(p['x'],p['z']))
            self.assertFalse(abs(p['x'])<2.3 and p['z']>6)
            for x,z in RUINS:self.assertGreater(math.hypot(p['x']-x,p['z']-z),2.25)
        for i,p in enumerate(a['trees']):
            for q in a['trees'][i+1:]:self.assertGreaterEqual(math.hypot(p['x']-q['x'],p['z']-q['z']),1.65)
if __name__=='__main__':unittest.main()
