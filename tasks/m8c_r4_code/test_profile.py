import math,unittest
from lake_profile import *
from prepare_r4 import shader, generator
class Tests(unittest.TestCase):
    def test_monotone(self):
        y=[bank(i/1000) for i in range(1300)]
        self.assertTrue(all(a<=b+1e-10 for a,b in zip(y,y[1:])))
        self.assertAlmostEqual(bank(1),SURFACE)
        self.assertAlmostEqual(bank(0),SURFACE-2.8)
    def test_disk_edge_hidden(self):
        # Actual triangulated floor sampled around every segment of the 96-gon boundary.
        for i in range(96):
            a,b=[math.tau*j/96 for j in [i,i+1]]
            for t in (0,.25,.5,.75,1):
                x=8*1.15*((1-t)*math.cos(a)+t*math.cos(b));z=6.6*1.15*((1-t)*math.sin(a)+t*math.sin(b))
                self.assertGreater(mesh_height(x,z)-SURFACE,.10)
    def test_actual_shore(self):
        for i in range(72):
            a=i*math.tau/72
            for rad,wet in ((.83,True),(1.14,False)):
                x,z=8*rad*math.cos(a),6.6*rad*math.sin(a)
                self.assertEqual(mesh_height(x,z)<SURFACE,wet)
    def test_triangles(self):
        for i in range(77):
            for j in range(77):
                x,z=-19+i*.5,-19+j*.5
                self.assertAlmostEqual(mesh_height(x,z),height(x,z))
    def test_shader(self):
        s='vec3 environmentFog(vec3 lit,vec3 world) {\n}\nvec3 jungleLake(vec3 base,vec3 n,float visibility) {\n}'
        t=shader(s,'// helper');self.assertEqual(t.count('frame.environmentEffects.w>=3.0'),2)
        with self.assertRaises(ValueError):shader(s+s,'')
    def test_generator(self):
        s="def height(x,z):\n return 0\n\ndef terrain():\n n=48\n lake=math.sqrt((mx/8.2)**2+(mz/6.8)**2);edge=max(abs(mx),abs(mz))\n key=\"sand\" if lake<1.28 else \"grass\"\n p=(8.0*math.cos(a),-.02,6.6*math.sin(a))\n out=ROOT/'assets/demo/m8c-r3/jungle-lake.glb';out.write_bytes(result)"
        t=generator(s); self.assertIn('n=96',t);self.assertIn('jungle-lake-r4.glb',t); self.assertIn('from lake_profile import height, radius',t)
if __name__=='__main__':unittest.main()
