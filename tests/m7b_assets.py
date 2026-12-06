from pathlib import Path
from PIL import Image
import subprocess,sys,tempfile,struct,json,importlib.util,math
root=Path(__file__).resolve().parents[1]; tool=root/'tools/assets/stylize_material.py'; geo=root/'tools/assets/generate_m7b_vegetation.py'
with tempfile.TemporaryDirectory() as t:
 p=Path(t); source=p/'source.png'; Image.new('RGB',(32,32),(118,135,99)).save(source)
 def run(*args,check=True): return subprocess.run([sys.executable,*map(str,args)],cwd=root,stdout=subprocess.PIPE,stderr=subprocess.PIPE,check=check)
 one=p/'one.png';two=p/'two.png'
 run(tool,source,one,'--variant','soft','--assume-srgb');run(tool,source,two,'--variant','soft','--assume-srgb');assert one.read_bytes()==two.read_bytes()
 run(tool,source,one,'--variant','fragmented','--assume-srgb');run(tool,source,two,'--variant','fragmented','--assume-srgb');assert one.read_bytes()==two.read_bytes()
 assert run(tool,source,p/'bad.png',check=False).returncode!=0
 assert run(tool,source,source,'--assume-srgb',check=False).returncode!=0
 bad=p/'icc.png';Image.new('RGB',(8,8)).save(bad,icc_profile=b'unknown profile');assert run(tool,bad,p/'icc-out.png','--assume-srgb',check=False).returncode!=0
 alpha=p/'alpha.png';Image.new('RGBA',(8,8)).save(alpha);assert run(tool,alpha,p/'alpha-out.png','--assume-srgb',check=False).returncode!=0
 a=p/'one.glb';b=p/'two.glb';run(geo,'--stone',one,'--bark',one,'--output',a);run(geo,'--stone',one,'--bark',one,'--output',b);assert a.read_bytes()==b.read_bytes()
 result=subprocess.run([sys.argv[1],str(a)],capture_output=True,text=True,check=True); assert result.stdout.strip()=='15 87'
 body=a.read_bytes();n=struct.unpack_from('<I',body,12)[0];doc=json.loads(body[20:20+n]);assert len(doc['nodes'])==87 and len(doc['materials'])==4
spec=importlib.util.spec_from_file_location('vegetation',geo); module=importlib.util.module_from_spec(spec); spec.loader.exec_module(module)
for name,mesh in module.build(714).items():
 assert len(mesh.pos)==len(mesh.norm)==len(mesh.uv) and max(mesh.idx)<len(mesh.pos)
 assert all(math.isfinite(v) for point in mesh.pos+mesh.norm+mesh.uv for v in point)
 for n in mesh.norm: assert abs(sum(v*v for v in n)-1)<1e-5
 for i in range(0,len(mesh.idx),3):
  ia,ib,ic=mesh.idx[i:i+3];p,q,r=(mesh.pos[x] for x in (ia,ib,ic)); cross=module.kit.cross(module.kit.sub(q,p),module.kit.sub(r,p)); assert module.kit.dot(cross,mesh.norm[ia])>1e-10,(name,i)
print('Offline determinism, protected input, profile/alpha rejection and vegetation importer: PASS')
