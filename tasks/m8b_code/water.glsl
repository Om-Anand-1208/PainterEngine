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
