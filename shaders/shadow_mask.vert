#version 450
layout(location=0) in vec3 position;
layout(location=3) in vec2 uv;
layout(location=0) out vec2 textureUV;
layout(push_constant) uniform ShadowObject { mat4 lightModel; } object;
void main() { gl_Position=object.lightModel*vec4(position,1); textureUV=uv; }
