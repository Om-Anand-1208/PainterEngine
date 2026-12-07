"""Verify the original fixture and current fail-closed importer behavior."""
import hashlib,json,struct,subprocess,sys,tempfile,zlib
from pathlib import Path
import mask_fixture
source,probe=sys.argv[1:]
with tempfile.TemporaryDirectory() as tmp:
    root=Path(tmp); a=root/'a.glb'; b=root/'b.glb'; mask_fixture.fixture(source,a);mask_fixture.fixture(source,b)
    assert a.read_bytes()==b.read_bytes()
    png=mask_fixture.png(); assert png==mask_fixture.png() and png[:8]==b'\x89PNG\r\n\x1a\n'
    size=struct.unpack_from('>I',png,33)[0]; assert png[37:41]==b'IDAT'
    rows=zlib.decompress(png[41:41+size]); assert len(rows)==4*(1+4*4)
    assert [rows[1+3],rows[1+7],rows[1+11],rows[1+15]]==[0,127,128,255]
    for mode,double in [('BLEND',False),('BLEND',True)]:
        p=root/(mode+str(double)+'.glb');mask_fixture.fixture(source,p,mode,double)
        result=subprocess.run([probe,str(p)],capture_output=True,text=True)
        assert result.returncode!=0 and 'Unsupported material alpha or double-sided mode' in result.stderr,(mode,double,result.stderr)
    for mode in ('MASK','OPAQUE'):
        p=root/(mode+'double.glb');mask_fixture.fixture(source,p,mode,True)
        assert subprocess.run([probe,str(p)],capture_output=True,text=True,check=True).stdout.strip()=='1 19'
    accepted=subprocess.run([probe,str(a)],capture_output=True,text=True,check=True)
    assert accepted.stdout.strip()=='1 19',accepted.stdout
    opaque=root/'opaque.glb';mask_fixture.fixture(source,opaque,'OPAQUE',False)
    result=subprocess.run([probe,str(opaque)],capture_output=True,text=True,check=True)
    assert result.stdout.strip()=='1 19',result.stdout
    print('Fixture SHA-256',hashlib.sha256(a.read_bytes()).hexdigest())
    print('Asymmetric alpha controls deterministic; MASK/opaque single and double import; BLEND rejects')
