"""Generate an opt-in shader candidate from pinned production source.
Does not touch repository source or activate the experiment."""
import argparse,hashlib
from pathlib import Path
EXPECTED="dd68d9951881e9ee0ce46f5249ee46bbb8bce9fb"
ANCHOR="float shadowVisibility(vec3 n) {"
RETURN="    return p.z - bias <= closest ? 1.0 : 0.0;"
def blob(b):return hashlib.sha1(f"blob {len(b)}\0".encode()+b).hexdigest()
def generate(s,fn):
    if s.count(ANCHOR)!=1 or s.count(RETURN)!=1 or "constant_id = 4" in s:
        raise ValueError("unexpected shader structure")
    s=s.replace(ANCHOR,"layout(constant_id = 4) const bool artSoftShadow = false;\n"+fn+"\n"+ANCHOR)
    return s.replace(RETURN,"    if (artSoftShadow) return artPcf4(p.xy * .5 + .5, p.z - bias);\n"+RETURN)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--repo',type=Path,default=Path('.'));p.add_argument('--output',type=Path,required=True);a=p.parse_args()
    raw=(a.repo/'shaders/shadow_scene.frag').read_bytes()
    if blob(raw)!=EXPECTED:raise SystemExit('source changed: manually review/rebase; no output')
    a.output.write_text(generate(raw.decode(),Path(__file__).with_name('shadow_filter.glsl').read_text()))
    print('Candidate written; compile and opt in via Vulkan specialization ID 4.')
