#!/usr/bin/env python3
"""Generate reviewable replacement shader candidates, never overwrite source.
Supports pinned v6 six SceneFrame variants. Native compilation pending.
"""
import argparse,re
from pathlib import Path
NAMES=['scene.frag','shadow_scene.frag','art_lit.frag','art_shadow.frag','hybrid_lit.frag','hybrid_shadow.frag']
TAIL='mat4 inverseViewProjection; vec4 eyeDensity; vec4 horizonStart; vec4 zenithEnabled; vec4 sunColourStrength;'
def patch(s,helper):
    def block(m):
        body=m.group(1)
        if 'inverseViewProjection' in body:raise ValueError('already patched')
        if 'lightViewProjection' not in body:body+=' mat4 lightViewProjection;'
        return 'uniform SceneFrame {'+body+' '+TAIL+' } frame;'
    s,n=re.subn(r'uniform SceneFrame\s*\{([^}]+)\}\s*frame;',block,s)
    if n!=1:raise ValueError('unexpected SceneFrame')
    if not re.search(r'layout\(location\s*=\s*4\) in vec3 worldPosition;',s):s=s.replace('void main() {','layout(location = 4) in vec3 worldPosition;\nvoid main() {',1)
    i=s.index('void main()');s=s[:i]+helper+'\n'+s[i:]
    # Apply only to the existing physically lit branch. Preserve diagnostics and legacy exactly.
    pat=r'(if \(lightingEnabled && !diagnosticUnlit && !diagnosticDepth\) \{\s*outColour = vec4\()(.+?)(, 1\.0\);\s*return;)'
    s,n=re.subn(pat,lambda m:m[1]+'environmentFog('+m[2]+', worldPosition)'+m[3],s,flags=re.S)
    if n!=1:raise ValueError('unexpected lit branch')
    return s
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('output',type=Path);a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True);helper=Path(__file__).with_name('atmosphere.glsl').read_text();results={n:patch((a.source/n).read_text(),helper) for n in NAMES}
    for n,s in results.items():
        f=a.output/n
        if f.exists() and f.read_text()!=s:raise FileExistsError(f)
    for n,s in results.items():(a.output/n).write_text(s)
    print('Generated',len(results),'shader candidates; not compiled')
