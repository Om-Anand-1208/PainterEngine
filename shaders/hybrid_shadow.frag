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
layout(location = 5) in vec3 localPosition;
layout(push_constant) uniform Artistic { layout(offset = 80) vec4 scales; layout(offset = 96) vec4 style; layout(offset = 112) vec4 coverage; } art;
uint hybridHash(uvec3 p, uint seed) {
    uint h=p.x*0x8da6b343u ^ p.y*0xd8163841u ^ p.z*0xcb1ab31fu ^ seed*0x9e3779b9u;
    h ^= h>>16; h *= 0x7feb352du; h ^= h>>15; h *= 0x846ca68bu; return h^(h>>16);
}
vec3 hybridAlbedo(vec3 base) {
    vec3 p=clamp(localPosition,vec3(-4096.0),vec3(4096.0));
    vec3 q=p*art.scales.z*vec3(.6, .6/art.style.y, .6);
    float footprint=max(max(fwidth(q.x),fwidth(q.y)),fwidth(q.z));
    float fade=1.0-smoothstep(.15,.75,footprint);
    // Baked stone is deliberately unchanged; neutral is exactly the standard path.
    if (art.scales.x==0.0 || art.scales.w==0.0 || art.style.x<=1.0 || fade==0.0) return base;
    float amount=art.scales.x*art.scales.w*fade;
    if (art.style.x==2.0) {
        // One integer hash per 3D cell gives two overlapping, unequal ellipsoids.
        ivec3 cell=ivec3(floor(q)); vec3 f=fract(q); uint h=hybridHash(uvec3(cell),uint(art.style.z));
        vec3 j=vec3(float(h&255u),float((h>>8)&255u),float((h>>16)&255u))/255.0;
        vec3 a=mix(vec3(.2),vec3(.8),j);
        vec3 b=mix(vec3(.2),vec3(.8),j.yzx);
        float r=mix(.25,.43,float((h>>24)&255u)/255.0);
        float d1=length((f-a)*vec3(1.0,1.35,1.0));
        float d2=length((f-b)*vec3(1.35,.85,1.0));
        float leaf=max(1.0-smoothstep(r-.10,r+.10,d1),1.0-smoothstep(r*.7-.08,r*.7+.08,d2));
        // Continuous low-frequency bands group marks; sine is a signal, not a hash.
        float group=.5+.5*sin(p.x*2.1 + sin(p.y*1.3+p.z*.7));
        float marks=leaf*mix(.3,1.0,group);
        vec3 change=vec3(-.10+marks*.23,.10+marks*.20,-.10+group*.08-marks*.12);
        return clamp(base*(1.0+amount*change),0.0,1.0);
    }
    // Continuous longitudinal grain, analytically faded with its coordinate footprint.
    float phase=q.x + .22*q.z + .16*sin(p.y*1.7 + art.style.z*.001);
    float grain=.5+.5*sin(phase*3.14159265);
    vec3 change=vec3(.12+grain*.12,.015+grain*.025,-.15-grain*.04);
    return clamp(base*(1.0+amount*change),0.0,1.0);
}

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
    if (art.coverage.x > 0.5 && sampled.a * art.coverage.z < art.coverage.y) discard;
    sampleColour = hybridAlbedo(sampleColour);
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
