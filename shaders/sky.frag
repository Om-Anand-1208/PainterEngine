#version 450
layout(location=0) in vec2 ndc;
layout(location=0) out vec4 outColour;
layout(set=0,binding=0,std140) uniform SceneFrame {
    mat4 viewProjection; vec4 lightDirection; vec4 ambient; vec4 direct; mat4 lightViewProjection;
    mat4 inverseViewProjection; vec4 eyeDensity; vec4 horizonStart; vec4 zenithEnabled; vec4 sunColourStrength;
} frame;
void main(){
    vec4 p=frame.inverseViewProjection*vec4(ndc,1.0,1.0);
    vec3 ray=normalize(p.xyz/p.w-frame.eyeDensity.xyz);
    vec3 sky=mix(frame.horizonStart.rgb,frame.zenithEnabled.rgb,sqrt(clamp(ray.y,0.0,1.0)));
    float sunDot=max(0.0,dot(ray,frame.lightDirection.xyz));
    float glow=pow(sunDot,32.0)*0.30+smoothstep(0.9992,0.9998,sunDot);
    sky=clamp(sky+frame.sunColourStrength.rgb*(frame.sunColourStrength.w*glow),0.0,1.0);
    outColour=vec4(sky,1.0);
}
