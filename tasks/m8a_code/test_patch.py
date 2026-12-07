from pathlib import Path
from patch_fragments import patch
base='''#version 450
layout(set = 0, binding = 0, std140) uniform SceneFrame { mat4 viewProjection; vec4 lightDirection; vec4 ambient; vec4 direct; } frame;
void main() {
    if (lightingEnabled && !diagnosticUnlit && !diagnosticDepth) {
        outColour = vec4(vertexColour * sampleColour * clamp(frame.ambient.rgb, 0.0, 1.0), 1.0);
        return;
    }
    outColour = diagnosticDepth ? vec4(gl_FragCoord.z, 0.0, 0.0, 1.0) : vec4(1);
}
'''
helper=Path(__file__).with_name('atmosphere.glsl').read_text();s=patch(base,helper)
assert 'mat4 lightViewProjection; mat4 inverseViewProjection;' in s
assert s.count('layout(location = 4) in vec3 worldPosition;')==1
assert 'environmentFog(vertexColour * sampleColour * clamp(frame.ambient.rgb, 0.0, 1.0), worldPosition)' in s
assert 'outColour = diagnosticDepth ? vec4(gl_FragCoord.z, 0.0, 0.0, 1.0) : vec4(1);' in s
shadow=base.replace('vec4 direct;', 'vec4 direct; mat4 lightViewProjection;').replace('void main() {','layout(location = 4) in vec3 worldPosition;\nvoid main() {');s=patch(shadow,helper)
assert s.count('lightViewProjection;')==1 and s.count('in vec3 worldPosition;')==1
try:patch(s,helper);raise AssertionError('double patch accepted')
except ValueError:pass
print('PASS: synthetic lit and shadow patch, diagnostic preservation, repeated patch rejection')
