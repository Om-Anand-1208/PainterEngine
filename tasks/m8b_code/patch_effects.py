#!/usr/bin/env python3
"""Reviewable shader transforms only; no writes unless --apply.
Host integration of the std140 tail, per-draw tag and phase is described separately.
"""
from pathlib import Path
import argparse,difflib
HERE=Path(__file__).resolve().parent

def once(s,a,b):
    if s.count(a)!=1:raise ValueError(f'expected unique anchor: {a!r}')
    return s.replace(a,b)
def transform(name,s):
    s=once(s,'vec4 sunColourStrength;', 'vec4 sunColourStrength; vec4 environmentEffects;')
    if name=='sky.frag':
        s=once(s,'void main(){',(HERE/'clouds.glsl').read_text()+'\nvoid main(){')
        s=once(s,'    outColour=vec4(sky,1.0);','    sky=m8bClouds(sky,ray);\n    outColour=vec4(sky,1.0);')
    else:
        s=once(s,'void main() {',(HERE/'water.glsl').read_text()+'\nvoid main() {')
        anchor='    if (lightingEnabled && !diagnosticUnlit && !diagnosticDepth) {'
        vis='shadowVisibility(n)' if name=='shadow_scene.frag' else '1.0'
        s=once(s,anchor,anchor+'\n        if(coverage.mask.w>0.5 && frame.environmentEffects.z>0.5) {\n            outColour=vec4(environmentFog(m8bWater(vertexColour*sampleColour,n,'+vis+'),worldPosition),1.0);\n            return;\n        }')
    return s

def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path.cwd());p.add_argument('--apply',action='store_true');a=p.parse_args();result={}
    for n in ['sky.frag','scene.frag','shadow_scene.frag']:
        f=a.root/'shaders'/n;old=f.read_text();new=transform(n,old);result[f]=new
        print(''.join(difflib.unified_diff(old.splitlines(True),new.splitlines(True),fromfile=str(f),tofile=str(f))),end='')
    if a.apply:
        for f,new in result.items():f.write_text(new)
if __name__=='__main__':main()
