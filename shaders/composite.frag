#version 450
layout(set=0,binding=0) uniform sampler2D sceneColour;
layout(location=0) in vec2 uv;
layout(location=0) out vec4 colour;
// Use linear sampling from an sRGB image view and sRGB swapchain attachment.
// No manual gamma or second rotation. Handle non-sRGB surfaces explicitly in host.
void main(){colour=vec4(texture(sceneColour,uv).rgb,1.0);}
