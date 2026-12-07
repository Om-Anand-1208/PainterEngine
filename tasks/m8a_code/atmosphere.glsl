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
