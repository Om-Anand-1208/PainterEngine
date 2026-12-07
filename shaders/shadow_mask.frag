#version 450
layout(location=0) in vec2 textureUV;
layout(set=0,binding=0) uniform sampler2D baseColour;
layout(push_constant) uniform Coverage { layout(offset=64) vec4 mask; } coverage;
void main() { if (texture(baseColour,textureUV).a * coverage.mask.z < coverage.mask.y) discard; }
