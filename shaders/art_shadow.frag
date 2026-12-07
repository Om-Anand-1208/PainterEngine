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
uint artHash(uvec3 p, uint seed) {
    uint h = p.x * 0x8da6b343u ^ p.y * 0xd8163841u ^ p.z * 0xcb1ab31fu ^ seed * 0x9e3779b9u;
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16);
}
float artRandom(ivec3 p, uint seed) { return float(artHash(uvec3(p),seed) & 0x00ffffffu) * (1.0 / 16777215.0); }
float artNoise(vec3 p, uint seed) {
    ivec3 i = ivec3(floor(p)); vec3 f=fract(p); vec3 u=f*f*(3.0-2.0*f);
    float a=mix(artRandom(i,seed),artRandom(i+ivec3(1,0,0),seed),u.x);
    float b=mix(artRandom(i+ivec3(0,1,0),seed),artRandom(i+ivec3(1,1,0),seed),u.x);
    float c=mix(artRandom(i+ivec3(0,0,1),seed),artRandom(i+ivec3(1,0,1),seed),u.x);
    float d=mix(artRandom(i+ivec3(0,1,1),seed),artRandom(i+ivec3(1,1,1),seed),u.x);
    return mix(mix(a,b,u.y),mix(c,d,u.y),u.z);
}
vec3 artisticAlbedo(vec3 base) {
    // Derivatives are taken on continuous bounded object-local coordinates before hashing.
    vec3 p=clamp(localPosition,vec3(-4096.0),vec3(4096.0));
    vec3 coarse=p*art.scales.y;
    vec3 fine=p*art.scales.z*vec3(1.0,1.0/art.style.y,1.0);
    float coarseFoot=max(max(fwidth(coarse.x),fwidth(coarse.y)),fwidth(coarse.z));
    float fineFoot=max(max(fwidth(fine.x),fwidth(fine.y)),fwidth(fine.z));
    float coarseFade=1.0-smoothstep(.35,1.5,coarseFoot);
    float fineFade=1.0-smoothstep(.3,1.25,fineFoot);
    if (art.scales.x == 0.0 || art.scales.w == 0.0 || (coarseFade == 0.0 && fineFade == 0.0)) return base;
    uint seed=uint(art.style.z);
    float broadValue=.5;
    if (coarseFade > 0.0) broadValue=artNoise(coarse,seed);
    float resolvedBroad=mix(.5,broadValue,coarseFade);
    float cluster=(resolvedBroad-.5)*1.6;
    float ink=0.0;
    if (fineFade > 0.0) {
        ivec3 cell=ivec3(floor(fine)); vec3 cellPos=fract(fine);
        vec3 jitter=vec3(artRandom(cell,seed+1u),artRandom(cell,seed+2u),artRandom(cell,seed+3u));
        float radius=mix(.18,.42,artRandom(cell,seed+4u));
        float dist=length(cellPos-mix(vec3(.18),vec3(.82),jitter));
        float mark=1.0-smoothstep(radius-.08,radius+.08,dist);
        ink=1.4*(mark-.10)*fineFade * mix(.45,1.0,resolvedBroad);
    }
    float delta=1.3*art.scales.x*art.scales.w;
    vec3 tint=vec3(cluster*.40+ink*.45, cluster*.22+ink*.18, -cluster*.24-ink*.16);
    if (art.style.x == 1.0) tint=vec3(cluster*.32+ink*.42, cluster*.12+ink*.10, -cluster*.30-ink*.18);
    else if (art.style.x == 2.0) tint=vec3(cluster*.30+ink*.54, cluster*.25+ink*.32, -cluster*.44-ink*.28);
    else if (art.style.x == 3.0) tint=vec3(cluster*.38+ink*.42, cluster*.12+ink*.16, -cluster*.30-ink*.24);
    vec3 palette=vec3(0);
    if (art.style.x == 1.0) palette=vec3(.035,.005,-.035);
    else if (art.style.x == 2.0) palette=vec3(-.16,.13,-.12);
    else if (art.style.x == 3.0) palette=vec3(.14,.015,-.17);
    return clamp(base*(vec3(1.0)+delta*(tint+palette)),0.0,1.0);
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
    sampleColour = artisticAlbedo(sampleColour);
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
