"""Create reviewable shader and generator candidates, no repository writes."""
import argparse, hashlib
from pathlib import Path
PIN={'shaders/scene.frag':'5d2474b6459f4435627246dce894877c98219c17','shaders/shadow_scene.frag':'0ce830b570a1c9a5adc2e2f8706770379882a4e3'}
HERE=Path(__file__).parent

def blob(b):return hashlib.sha1(f'blob {len(b)}\0'.encode()+b).hexdigest()
def once(s,a,b):
    if s.count(a)!=1:raise ValueError('unexpected source: '+a[:90])
    return s.replace(a,b,1)
def shader(s,helper):
    anchor='vec3 environmentFog(vec3 lit,vec3 world) {'
    s=once(s,anchor,helper+'\n'+anchor+'\n    if(frame.zenithEnabled.w>=.5 && frame.environmentEffects.w>=3.0) return r4Mist(lit,world);')
    anchor='vec3 jungleLake(vec3 base,vec3 n,float visibility) {'
    return once(s,anchor,anchor+'\n    if(frame.environmentEffects.w>=3.0) return r4Water(base,n,visibility);')
def generator(s):
    a=s.index('def height(x,z):');b=s.index('\ndef terrain():',a)
    s=s[:a]+'from lake_profile import height\n'+s[b:]
    s=once(s,'n=48','n=96')
    s=once(s,'from lake_profile import height','from lake_profile import height, radius')
    s=once(s,'lake=math.sqrt((mx/8.2)**2+(mz/6.8)**2);edge=max(abs(mx),abs(mz))','lake=radius(mx,mz);edge=max(abs(mx),abs(mz))')
    s=once(s,"if lake<1.28 else","if lake<1.16 else")
    s=once(s,'8.0*math.cos(a),-.02,6.6*math.sin(a)','8.0*1.15*math.cos(a),-.02,6.6*1.15*math.sin(a)')
    s=once(s,"out=ROOT/'assets/demo/m8c-r3/jungle-lake.glb';out.write_bytes(result)","out=ROOT/'assets/demo/m8c-r4/jungle-lake-r4.glb';out.parent.mkdir(parents=True,exist_ok=True);out.write_bytes(result)")
    return s
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--repo',type=Path,default=Path('.'));p.add_argument('--output',type=Path,required=True);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    for path,sha in PIN.items():
        raw=(a.repo/path).read_bytes()
        if blob(raw)!=sha:raise SystemExit(f'{path}: changed; inspect and rebase, not blindly apply')
        (a.output/Path(path).name).write_text(shader(raw.decode(),(HERE/'lake_visual.glsl').read_text()))
    raw=(a.repo/'tools/art/m8cr3_jungle_lake.py').read_bytes()
    if blob(raw)!='3a7424d4cb20bb97c9b537464cddca561dcba2b6':raise SystemExit('terrain generator changed; inspect and rebase')
    (a.output/'m8cr4_jungle_lake.py').write_text(generator(raw.decode()))
    print('Candidates written. Review integration.md; do not run generator from /tmp (ROOT depends on its final tools/art/ location).')
