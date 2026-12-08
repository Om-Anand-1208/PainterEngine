#version 450
layout(constant_id = 0) const bool diagnosticUnlit = false;
layout(constant_id = 5) const bool animeTone = false;
layout(constant_id = 1) const bool diagnosticExplicitLod = false;
layout(constant_id = 3) const bool lightingEnabled = false;
layout(constant_id = 2) const bool diagnosticDepth = false;
layout(location = 0) in vec3 worldNormal;
layout(location = 1) in vec3 vertexColour;
layout(location = 2) in vec2 textureUV;
layout(location = 3) in float diagnosticLod;
layout(set = 0, binding = 0, std140) uniform SceneFrame { mat4 viewProjection; vec4 lightDirection; vec4 ambient; vec4 direct; mat4 lightViewProjection;  mat4 inverseViewProjection; vec4 eyeDensity; vec4 horizonStart; vec4 zenithEnabled; vec4 sunColourStrength; vec4 environmentEffects; } frame;
layout(set = 1, binding = 0) uniform sampler2D baseColour;
layout(set = 2, binding = 0) uniform sampler2D shadowDepth;
layout(location = 4) in vec3 worldPosition;
layout(constant_id = 4) const bool artSoftShadow = false;
// Original four-comparison bilinear PCF; compares depth BEFORE interpolation.
// Called only after the original light clip checks. The depth sampler stays nearest.
float artPcf4(vec2 uv, float receiver) {
    ivec2 size=textureSize(shadowDepth,0);
    vec2 pixel=uv*vec2(size)-vec2(0.5);
    ivec2 base=ivec2(floor(pixel));
    vec2 f=fract(pixel);
    ivec2 hi=size-ivec2(1);
    float a=receiver<=texelFetch(shadowDepth,clamp(base,ivec2(0),hi),0).r?1.0:0.0;
    float b=receiver<=texelFetch(shadowDepth,clamp(base+ivec2(1,0),ivec2(0),hi),0).r?1.0:0.0;
    float c=receiver<=texelFetch(shadowDepth,clamp(base+ivec2(0,1),ivec2(0),hi),0).r?1.0:0.0;
    float d=receiver<=texelFetch(shadowDepth,clamp(base+ivec2(1,1),ivec2(0),hi),0).r?1.0:0.0;
    return mix(mix(a,b,f.x),mix(c,d,f.x),f.y);
}

float shadowVisibility(vec3 n) {
    vec4 clip = frame.lightViewProjection * vec4(worldPosition,1);
    if (clip.w <= 0.0 || isnan(clip.w) || isinf(clip.w)) return 1.0;
    vec3 p = clip.xyz / clip.w;
    if (any(lessThan(p,vec3(-1,-1,0))) || any(greaterThan(p,vec3(1,1,1)))) return 1.0;
    float closest = texture(shadowDepth, p.xy * .5 + .5).r;
    float bias = 0.0015 + 0.004 * (1.0 - clamp(dot(n, frame.lightDirection.xyz), 0.0, 1.0));
    if (artSoftShadow) return artPcf4(p.xy * .5 + .5, p.z - bias);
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

// Insert after environmentFog; only standard lit/shadow colour branches call this.
// Opaque stylized surface, not a transmission/reflection simulation.
vec3 m8bWater(vec3 base, vec3 n, float visibility) {
    vec3 offset=frame.eyeDensity.xyz-worldPosition;
    vec3 v=offset*inversesqrt(max(dot(offset,offset),1e-8));
    vec2 p=worldPosition.xz;
    float phase=frame.environmentEffects.x;
    float a=dot(p,vec2(5,3))+12.0*phase;
    float b=dot(p,vec2(-2,7))-7.0*phase;
    // Fade unresolved ripple bands instead of hard aliasing at grazing angles.
    float fa=1.0-smoothstep(0.6,2.8,fwidth(a));
    float fb=1.0-smoothstep(0.6,2.8,fwidth(b));
    float ripple=.5*sin(a)*fa+.5*sin(b)*fb;
    vec3 wn=normalize(vec3(.045*cos(a)*fa+.025*cos(b)*fb,1.0,.028*cos(a)*fa+.075*cos(b)*fb));
    float f=1.0-clamp(dot(wn,v),0.0,1.0);float f2=f*f;
    float fresnel=.04+.96*f2*f2*f;
    vec3 sky=environmentSkyBase(reflect(-v,wn));
    vec3 body=base*clamp(frame.ambient.rgb+frame.direct.rgb*max(dot(n,frame.lightDirection.xyz),0.0)*visibility,0.0,1.0);
    body=clamp(body*(1.0+.16*ripple),0.0,1.0);
    vec3 h=v+frame.lightDirection.xyz;h*=inversesqrt(max(dot(h,h),1e-8));
    float glint=smoothstep(.965,.998,max(dot(wn,h),0.0))*visibility;
    return clamp(mix(body,sky,fresnel*.72)+frame.sunColourStrength.rgb*glint*.18,0.0,1.0);
}

// A bounded, opt-in value remap: keep source hue and texture detail.
vec3 animeMaterial(vec3 colour) {
    float value=dot(colour,vec3(.2126,.7152,.0722));
    float compressed=mix(value,smoothstep(0.04,0.80,value),0.35);
    return clamp(colour*(compressed/max(value,0.001)),0.0,1.0);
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
        if(!diagnosticExplicitLod && coverage.mask.w>0.5 && frame.environmentEffects.z>0.5) {
            outColour=vec4(environmentFog(m8bWater(vertexColour*sampleColour,n,shadowVisibility(n)),worldPosition),1.0);
            return;
        }
        if (animeTone && !diagnosticExplicitLod) sampleColour=animeMaterial(sampleColour);
        outColour = vec4(environmentFog(vertexColour * sampleColour * clamp(frame.ambient.rgb + frame.direct.rgb * max(dot(n, frame.lightDirection.xyz), 0.0) * shadowVisibility(n), 0.0, 1.0), worldPosition), 1.0);
        return;
    }
    // Preserve the legacy orientation cue and diagnostic specializations.
    float facing = dot(n, normalize(vec3(-0.5, 0.85, 0.45)));
    float orientation = diagnosticUnlit ? 1.0 : (0.58 + 0.40 * facing);
    outColour = diagnosticDepth ? vec4(gl_FragCoord.z, 0.0, 0.0, 1.0)
                                : vec4(vertexColour * sampleColour * orientation, 1.0);
}
