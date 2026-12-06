#version 450
layout(location=0) in vec3 position;
layout(push_constant) uniform ShadowObject { mat4 lightViewProjection; mat4 model; } object;
void main() { gl_Position = object.lightViewProjection * object.model * vec4(position,1); }
