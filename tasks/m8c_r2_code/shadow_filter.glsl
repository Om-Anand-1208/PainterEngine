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
