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
layout(set = 0, binding = 0, std140) uniform SceneFrame { mat4 viewProjection; vec4 lightDirection; vec4 ambient; vec4 direct; mat4 lightViewProjection;  mat4 inverseViewProjection; vec4 eyeDensity; vec4 horizonStart; vec4 zenithEnabled; vec4 sunColourStrength; vec4 environmentEffects; vec4 lakeSplash; vec4 lakeWind; vec4 lakeRipples[4]; } frame;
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
// R4 opt-in helpers: append after environmentSkyBase, before environmentFog.
// No scene colour/depth sampling: opaque approximation, not refraction.
float r4Radius(vec2 p) {
    vec2 q=p/vec2(8.0,6.6);float angle=dot(q,q)>1e-10?atan(q.y,q.x):0.0;
    return length(q)/(1.0+.045*sin(3.0*angle+.7)+.03*cos(5.0*angle-.4));
}
float r4Hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float r4Noise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(r4Hash(i),r4Hash(i+vec2(1,0)),f.x),mix(r4Hash(i+vec2(0,1)),r4Hash(i+vec2(1,1)),f.x),f.y);}
vec3 r4Mist(vec3 lit, vec3 world) {
    vec3 delta=world-frame.eyeDensity.xyz;float dist=length(delta);
    if(dist<1e-5)return lit;
    bool underwater=frame.environmentEffects.w>3.5;
    if(underwater){
        // Approximate submerged ray length until it crosses the horizontal surface.
        float fraction=world.y>-.02?clamp((-.02-frame.eyeDensity.y)/max(delta.y,1e-5),0.,1.):1.;
        float len=dist*fraction;
        vec3 transmission=exp(-min(vec3(60.),vec3(.48,.19,.13)*len));
        vec2 q=world.xz;float t=frame.environmentEffects.x;
        float band=1.-smoothstep(.5,2.,max(fwidth(q.x),fwidth(q.y))*8.);
        if(world.y<-.02 && r4Radius(world.xz)<1.) {
            vec2 flow=vec2(cos(t),sin(t))*.20;
            float warp=r4Noise(q*.48+flow);
            float field=r4Noise(q*1.15+vec2(warp*1.8,-warp*1.3)-flow);
            float c=pow(max(0.,1.-abs(field-.51)*7.),4.);
            lit+=vec3(.07,.16,.12)*c*band*exp(-.5*max(0.,-.02-world.y));
        }
        return clamp(lit*transmission+vec3(.012,.21,.23)*(1.-transmission),0.,1.);
    }
    // Background haze starts at 6 m; local lake mist remains close to the water.
    float haze=1.-exp(-.004*max(0.,dist-6.));
    vec3 fogged=mix(lit,environmentSkyBase(delta/dist),haze);
    float density=0.;
    for(int i=0;i<6;++i){
        vec3 p=frame.eyeDensity.xyz+delta*((float(i)+.5)/6.);
        density+=(1.-smoothstep(.87,1.06,r4Radius(p.xz)))*exp(-abs(p.y-.20)*4.5);
    }
    float mist=min(.10,1.-exp(-.040*dist*density/6.));
    return mix(fogged,vec3(.55,.72,.69),mist);
}
vec3 r4Water(vec3 base,vec3 n,float visibility,bool paintedOverride) {
    vec2 p=worldPosition.xz;float t=frame.lakeWind.w;
    vec2 direction=normalize(frame.lakeWind.xy),crosswind=vec2(-direction.y,direction.x);
    float strength=frame.lakeWind.z;
    float r=r4Radius(p);float shallow=smoothstep(.78,1.01,r);
    float a=dot(p,direction*2.6+crosswind*.7)+.7*sin(dot(p,crosswind)*.54+2.*t)+3.*t;
    float b=dot(p,crosswind*3.2+direction*.6)+.5*sin(dot(p,direction)*.63-t)-2.*t;
    float fa=1.-smoothstep(.65,2.7,fwidth(a)),fb=1.-smoothstep(.65,2.7,fwidth(b));
    vec2 slope=(direction*.055*cos(a)*fa+crosswind*.045*cos(b)*fb)*strength;
    vec3 wn=normalize(vec3(-slope.x,1.,-slope.y));
    if(n.y<0.)wn=-wn;
    vec3 offset=frame.eyeDensity.xyz-worldPosition;
    vec3 v=offset*inversesqrt(max(dot(offset,offset),1e-8));
    float f=.02+.98*pow(1.-clamp(dot(wn,v),0.,1.),5.);
    vec3 body=mix(vec3(.012,.27,.34),vec3(.10,.60,.47),shallow);
    vec2 windOffset=(direction*sin(t)+crosswind*(1.-cos(t)))*(.12*strength);
    float patches=r4Noise(p*vec2(.8,1.25)+windOffset);
    float clusters=smoothstep(.38,.73,patches);
    body=mix(body,base,paintedOverride ? .88 : .015)*mix(.84,1.13,clusters);
    body*=clamp(frame.ambient.rgb+frame.direct.rgb*max(wn.y,0.)*visibility,0.,1.);
    vec3 refl=environmentSkyBase(reflect(-v,wn));
    float lines=smoothstep(.66,.79,r4Noise(p*vec2(1.4,2.3)+windOffset*1.2))*fa*fb*strength;
    // Intermittent shoreline highlights, not a continuous white border.
    float edge=(1.-smoothstep(.0,.023,abs(r-.975)))*smoothstep(-.3,.5,sin(p.x*3.+p.y*4.+t));
    float splash=0.;
    for(int i=0;i<4;++i){
        vec4 ring=frame.lakeRipples[i];
        if(ring.w>.001 && ring.z<3.){
            float dist=length(p-ring.xy),radius=ring.z*(.8+.7*sqrt(ring.w));
            float width=max(.035,fwidth(dist)*1.2);
            float band=1.-smoothstep(width,width*2.4,abs(dist-radius));
            splash+=band*ring.w*exp(-ring.z*1.3);
        }
    }
    splash=clamp(splash,0.,1.);
    if(n.y<0.) return clamp(mix(vec3(.045,.38,.42),refl,.22)+vec3(.22,.34,.33)*lines*.35,0.,1.);
    return clamp(mix(body,refl,f*.45)+vec3(.52,.84,.80)*(lines*.07*visibility+edge*.18+splash*.36),0.,1.);
}

vec3 environmentFog(vec3 lit,vec3 world) {
    if(frame.zenithEnabled.w>=.5 && frame.environmentEffects.w>=3.0) return r4Mist(lit,world);
    if(frame.zenithEnabled.w<0.5 || frame.eyeDensity.w==0.0) return lit;
    vec3 offset=world-frame.eyeDensity.xyz;
    float distanceToEye=length(offset);
    if(distanceToEye<=frame.horizonStart.w || distanceToEye<=1e-6) return lit;
    float t=exp(-min(80.0,frame.eyeDensity.w*max(0.0,distanceToEye-frame.horizonStart.w)));
    vec3 fogged=mix(environmentSkyBase(offset/distanceToEye),lit,t);
    if (frame.environmentEffects.w > 1.5) {
        float underwaterTransmission=exp(-.19*distanceToEye);
        return mix(vec3(.015,.20,.23),lit,underwaterTransmission);
    }
    if (frame.environmentEffects.w > 0.5) {
        // Bounded approximation of mist in the lake volume, integrated along the view ray.
        float density=0.0;
        for (int i=0;i<4;++i) {
            vec3 p=frame.eyeDensity.xyz+offset*((float(i)+.5)/4.0);
            float footprint=1.0-smoothstep(.85,1.15,length(p.xz/vec2(8.0,6.6)));
            density+=footprint*exp(-abs(p.y-.4)*2.0);
        }
        float mist=min(.38,1.0-exp(-.12*distanceToEye*density*.25));
        fogged=mix(fogged,vec3(.48,.68,.69),mist);
    }
    return fogged;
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

// Surface-attached slow color variation for the explicitly selected jungle lake.
float lakeHash(vec2 p) { return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }
float lakeNoise(vec2 p) {
    vec2 i=floor(p),f=fract(p); f=f*f*(3.0-2.0*f);
    return mix(mix(lakeHash(i),lakeHash(i+vec2(1,0)),f.x),mix(lakeHash(i+vec2(0,1)),lakeHash(i+vec2(1,1)),f.x),f.y);
}
vec3 jungleLake(vec3 base,vec3 n,float visibility,bool paintedOverride) {
    if(frame.environmentEffects.w>=3.0) return r4Water(base,n,visibility,paintedOverride);
    vec2 p=worldPosition.xz; float phase=frame.environmentEffects.x;
    vec2 drift=.12*vec2(cos(phase),sin(phase));
    float broad=lakeNoise(p*.35+drift);
    float fine=lakeNoise(p*.9+vec2(broad*.7,.08*sin(phase)));
    float detail=(fine-.5)*(1.0-smoothstep(.5,1.8,max(fwidth(p.x),fwidth(p.y))));
    vec3 painted=mix(vec3(.012,.20,.22),vec3(.035,.46,.42),clamp(.35+.48*broad+.18*detail,0.,1.));
    vec3 body=mix(base,painted,.20)*(0.92+.16*broad);
    body*=clamp(frame.ambient.rgb+frame.direct.rgb*max(dot(n,frame.lightDirection.xyz),0.0)*visibility,0.,1.);
    vec3 towardEye=normalize(frame.eyeDensity.xyz-worldPosition);
    float f=pow(1.0-clamp(dot(n,towardEye),0.,1.),3.0);
    vec3 reflected=environmentSkyBase(reflect(-towardEye,n));
    vec3 result=mix(body,reflected,.06+.18*f);
    float gleam=smoothstep(.75,.95,broad*.65+fine*.35)*.08*visibility;
    float splash=0.0;
    if(frame.lakeSplash.w>0.5) {
        float radius=length(p-frame.lakeSplash.xy);
        float ring=abs(radius-frame.lakeSplash.z*2.0);
        splash=(1.0-smoothstep(.045,.14,ring))*exp(-frame.lakeSplash.z*1.5)*.32;
    }
    return clamp(result+vec3(.60,.94,.88)*(gleam+splash),0.,1.);
}

// A bounded, opt-in value remap: keep source hue and texture detail.
vec3 animeMaterial(vec3 colour) {
    float value=dot(colour,vec3(.2126,.7152,.0722));
    float compressed=mix(value,smoothstep(0.04,0.80,value),0.35);
    return clamp(colour*(compressed/max(value,0.001)),0.0,1.0);
}

void main() {
    vec2 sampleUV=textureUV;
    if(!diagnosticExplicitLod && coverage.mask.w>2.5 && frame.environmentEffects.z>.5) {
        float phase=frame.lakeWind.w;vec2 direction=normalize(frame.lakeWind.xy);
        vec2 crosswind=vec2(-direction.y,direction.x);
        sampleUV+=(direction*sin(phase)+crosswind*(1.-cos(phase)))*(.008*frame.lakeWind.z);
    }
    vec4 sampled = diagnosticExplicitLod ? textureLod(baseColour, textureUV, diagnosticLod) : texture(baseColour, sampleUV);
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
            float visibility=shadowVisibility(n);
            vec3 water=coverage.mask.w>1.5 ? jungleLake(vertexColour*sampleColour,n,visibility,coverage.mask.w>2.5) : m8bWater(vertexColour*sampleColour,n,visibility);
            outColour=vec4(environmentFog(water,worldPosition),1.0);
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
