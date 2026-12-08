from patch_effects import transform
from benchmark_m8b import summary
# Test the actual transformation helper on its inspected anchor structure.
base='vec4 sunColourStrength;\nvoid main() {\n    if (lightingEnabled && !diagnosticUnlit && !diagnosticDepth) {\n'
for n in ['scene.frag','shadow_scene.frag']:
    s=transform(n,base);assert s.count('vec4 environmentEffects;')==1 and 'coverage.mask.w>0.5' in s and 'm8bWater(' in s
    assert ('shadowVisibility(n)' in s)==(n=='shadow_scene.frag')
s=transform('sky.frag','vec4 sunColourStrength;\nvoid main(){\n    outColour=vec4(sky,1.0);\n}');assert 'sky=m8bClouds(sky,ray)' in s
try:transform('sky.frag','unmatched');raise AssertionError('anchor must fail')
except ValueError:pass
assert summary('PAINTER_SUMMARY kind=gpu n=300 median=1 p95=2 p99=3 max=4 miss=0 mean=1.5')['n']==300
print('PASS shader anchor transformation, fail-closed behavior, timing parser')
