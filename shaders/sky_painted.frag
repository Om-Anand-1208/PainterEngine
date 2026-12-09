#version 450
// Separate opt-in shader candidate based on pinned PainterEngine sky interface.
// set 1 is NEW: native sky image owner + sampler, not the existing camera descriptor.
layout(location=0) in vec2 ndc;
layout(location=0) out vec4 outColour;
layout(set=0,binding=0,std140) uniform SceneFrame {
    mat4 viewProjection; vec4 lightDirection; vec4 ambient; vec4 direct; mat4 lightViewProjection;
    mat4 inverseViewProjection; vec4 eyeDensity; vec4 horizonStart; vec4 zenithEnabled; vec4 sunColourStrength; vec4 environmentEffects;
} frame;
layout(set=1,binding=0) uniform sampler2D paintedPanorama;
const float PI=3.14159265358979323846;
void main(){
    if((frame.environmentEffects.w>1.5 && frame.environmentEffects.w<2.5) || frame.environmentEffects.w>3.5){outColour=vec4(.015,.20,.23,1.0);return;}
    vec4 p=frame.inverseViewProjection*vec4(ndc,1.0,1.0);
    vec3 ray=normalize(p.xyz/p.w-frame.eyeDensity.xyz);
    vec2 uv=vec2(atan(ray.z,ray.x)/(2.0*PI)+0.5,0.5-asin(clamp(ray.y,-1.0,1.0))/PI);
    // Derivatives of unwrapped longitude may cross the atan seam. Adjust before sample.
    vec2 dx=dFdx(uv),dy=dFdy(uv);
    dx.x-=round(dx.x);dy.x-=round(dy.x);
    // Image is sRGB sampled to linear. No extra gamma correction or duplicate lighting.
    vec3 painted=textureGrad(paintedPanorama,uv,dx,dy).rgb;
    // Fixed daytime art study. Horizon below ground remains analytic to avoid floating cards.
    vec3 analytic=mix(frame.horizonStart.rgb,frame.zenithEnabled.rgb,sqrt(clamp(ray.y,0.0,1.0)));
    outColour=vec4(mix(analytic,painted,smoothstep(-0.08,0.08,ray.y)),1.0);
}
