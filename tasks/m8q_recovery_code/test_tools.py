import copy
import unittest
from validate_evidence import validate
from prepare_patch import once, blob
def fixture():
    def config(t):
        return dict(tier=t,scale={"low":65,"medium":80,"ultra":100}[t],
                    shadow=2048 if t=="ultra" else 512,fps=30,
                    clouds=t!="low",water=t!="low")
    rows=[]
    for a,b in [("medium","ultra"),("ultra","low"),("low","medium")]:
        for kind in ("injected","success"):
            old,new=config(a),config(b)
            rows.append(dict(id=f"{a}-{b}-{kind}",kind=kind,before=old,requested=new,
                after=old if kind=="injected" else new,
                result="rejected" if kind=="injected" else "committed",
                injection_reached=True,saved_before=a,saved_after=a,
                wsi_before=1,wsi_after=1,pose_preserved=True,frames_after=120,validation_errors=0))
    return dict(commit="synthetic",apk_sha256="synthetic",device="synthetic",cases=rows)
class Test(unittest.TestCase):
    def test_valid(self): self.assertEqual(validate(fixture()),[])
    def test_failures(self):
        for key,val in [("after",{}),("saved_after","bad"),("wsi_after",2),
                        ("injection_reached",False),("frames_after",0),("validation_errors",1)]:
            f=fixture();f["cases"][0][key]=val
            self.assertTrue(validate(f),key)
    def test_missing(self):
        f=fixture();f["cases"].pop(0);self.assertTrue(validate(f))
    def test_anchor(self):
        self.assertEqual(once("abc","b","d"),"adc")
        with self.assertRaises(ValueError): once("bb","b","d")
        self.assertEqual(blob(b""),"e69de29bb2d1d6434b8b29ae775ad8c2e48c5391")
if __name__=="__main__": unittest.main()
