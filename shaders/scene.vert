#version 450
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 colour;
layout(location = 3) in vec2 uv;
layout(set = 0, binding = 0, std140) uniform Camera { mat4 viewProjection; } camera;
layout(push_constant) uniform Object { mat4 model; vec4 tint; } object;
layout(location = 0) out vec3 worldNormal;
layout(location = 1) out vec3 vertexColour;
layout(location = 2) out vec2 textureUV;
layout(location = 3) out float diagnosticLod;
layout(location = 4) out vec3 worldPosition;
layout(location = 5) out vec3 localPosition;

void main() {
    vec4 world = object.model * vec4(position, 1);
    gl_Position = camera.viewProjection * object.model * vec4(position, 1);
    worldPosition = world.xyz;
    localPosition = position;
    worldNormal = transpose(inverse(mat3(object.model))) * normal;
    vertexColour = colour * object.tint.rgb;
    textureUV = uv;
    diagnosticLod = object.tint.a;
}
