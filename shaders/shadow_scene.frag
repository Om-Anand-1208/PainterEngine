#version 450
layout(constant_id = 0) const bool diagnosticUnlit = false;
layout(constant_id = 1) const bool diagnosticExplicitLod = false;
layout(constant_id = 3) const bool lightingEnabled = false;
layout(constant_id = 2) const bool diagnosticDepth = false;
layout(location = 0) in vec3 worldNormal;
layout(location = 1) in vec3 vertexColour;
layout(location = 2) in vec2 textureUV;
layout(location = 3) in float diagnosticLod;
layout(set = 0, binding = 0, std140) uniform SceneFrame { mat4 viewProjection; vec4 lightDirection; vec4 ambient; vec4 direct; mat4 lightViewProjection;  mat4 inverseViewProjection; vec4 eyeDensity; vec4 horizonStart; vec4 zenithEnabled; vec4 sunColourStrength; } frame;
layout(set = 1, binding = 0) uniform sampler2D baseColour;
layout(set = 2, binding = 0) uniform sampler2D shadowDepth;
layout(location = 4) in vec3 worldPosition;
float shadowVisibility(vec3 n) {
    vec4 clip = frame.lightViewProjection * vec4(worldPosition,1);
    if (clip.w <= 0.0 || isnan(clip.w) || isinf(clip.w)) return 1.0;
    vec3 p = clip.xyz / clip.w;
    if (any(lessThan(p,vec3(-1,-1,0))) || any(greaterThan(p,vec3(1,1,1)))) return 1.0;
    float closest = texture(shadowDepth, p.xy * .5 + .5).r;
    float bias = 0.0015 + 0.004 * (1.0 - clamp(dot(n, frame.lightDirection.xyz), 0.0, 1.0));
    return p.z - bias <= closest ? 1.0 : 0.0;
}
layout(push_constant) uniform Coverage { layout(offset = 112) vec4 mask; } coverage;
layout(location = 0) out vec4 outColour;

// Insert after SceneFrame declaration, before main. All RGB linear.
vec3 environmentSkyBase(vec3 ray) {
    return mix(frame.horizonStart.rgb,frame.zenithEnabled.rgb,sqrt(clamp(ray.y,0.0,1.0)));
}
vec3 environmentFog(vec3 lit,vec3 world) {
    if(frame.zenithEnabled.w<0.5 || frame.eyeDensity.w==0.0) return lit;
    vec3 offset=world-frame.eyeDensity.xyz;
    float distanceToEye=length(offset);
    if(distanceToEye<=frame.horizonStart.w || distanceToEye<=1e-6) return lit;
    float t=exp(-min(80.0,frame.eyeDensity.w*max(0.0,distanceToEye-frame.horizonStart.w)));
    return mix(environmentSkyBase(offset/distanceToEye),lit,t);
}

void main() {
    vec4 sampled = diagnosticExplicitLod ? textureLod(baseColour, textureUV, diagnosticLod) : texture(baseColour, textureUV);
    vec3 sampleColour = sampled.rgb;
    if (coverage.mask.x > 0.5 && sampled.a * coverage.mask.z < coverage.mask.y) discard;
    float largest = max(max(abs(worldNormal.x), abs(worldNormal.y)), abs(worldNormal.z));
    vec3 n = vec3(0);
    if (largest > 1e-20 && !isinf(largest) && !isnan(largest)) {
        vec3 scaledNormal = worldNormal / largest;
        n = scaledNormal * inversesqrt(dot(scaledNormal, scaledNormal));
    }
    if (!gl_FrontFacing) n = -n;
    if (lightingEnabled && !diagnosticUnlit && !diagnosticDepth) {
        outColour = vec4(environmentFog(vertexColour * sampleColour * clamp(frame.ambient.rgb + frame.direct.rgb * max(dot(n, frame.lightDirection.xyz), 0.0) * shadowVisibility(n), 0.0, 1.0), worldPosition), 1.0);
        return;
    }
    // Preserve the legacy orientation cue and diagnostic specializations.
    float facing = dot(n, normalize(vec3(-0.5, 0.85, 0.45)));
    float orientation = diagnosticUnlit ? 1.0 : (0.58 + 0.40 * facing);
    outColour = diagnosticDepth ? vec4(gl_FragCoord.z, 0.0, 0.0, 1.0)
                                : vec4(vertexColour * sampleColour * orientation, 1.0);
}
