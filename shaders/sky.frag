#version 450
layout(location=0) in vec2 ndc;
layout(location=0) out vec4 outColour;
layout(set=0,binding=0,std140) uniform SceneFrame {
    mat4 viewProjection; vec4 lightDirection; vec4 ambient; vec4 direct; mat4 lightViewProjection;
    mat4 inverseViewProjection; vec4 eyeDensity; vec4 horizonStart; vec4 zenithEnabled; vec4 sunColourStrength; vec4 environmentEffects;
} frame;
// Two low-frequency value-noise bands; no textures, loops or extra render pass.
float m8bHash(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float m8bNoise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.0-2.0*f);return mix(mix(m8bHash(i),m8bHash(i+vec2(1,0)),f.x),mix(m8bHash(i+vec2(0,1)),m8bHash(i+vec2(1,1)),f.x),f.y);}
vec3 m8bClouds(vec3 sky,vec3 ray){
    if(frame.environmentEffects.y<=0.0||ray.y<=.03)return sky;
    float phase=frame.environmentEffects.x;
    vec2 p=ray.xz/(ray.y+.35)*2.8+vec2(cos(phase),sin(phase))*.15;
    float n=.7*m8bNoise(p)+.3*m8bNoise(p*2.4+vec2(13,7));
    float shape=smoothstep(.49,.66,n)*smoothstep(.03,.18,ray.y);
    vec3 cloud=mix(vec3(.54,.65,.79),vec3(.98,.97,.92),smoothstep(.54,.74,n));
    return mix(sky,cloud,shape*frame.environmentEffects.y);
}

void main(){
    if((frame.environmentEffects.w>1.5 && frame.environmentEffects.w<2.5) || frame.environmentEffects.w>3.5){outColour=vec4(.015,.20,.23,1.0);return;}
    vec4 p=frame.inverseViewProjection*vec4(ndc,1.0,1.0);
    vec3 ray=normalize(p.xyz/p.w-frame.eyeDensity.xyz);
    vec3 sky=mix(frame.horizonStart.rgb,frame.zenithEnabled.rgb,sqrt(clamp(ray.y,0.0,1.0)));
    float sunDot=max(0.0,dot(ray,frame.lightDirection.xyz));
    float glow=pow(sunDot,32.0)*0.30+smoothstep(0.9992,0.9998,sunDot);
    sky=clamp(sky+frame.sunColourStrength.rgb*(frame.sunColourStrength.w*glow),0.0,1.0);
    sky=m8bClouds(sky,ray);
    outColour=vec4(sky,1.0);
}
