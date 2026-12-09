#pragma once
// CPU reference and explicit std140 tail; no GLM/Vulkan dependencies.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
namespace m8a {
using V3=std::array<float,3>;
using V4=std::array<float,4>;
struct Config {
    bool enabled=false;
    // Optional image material uploaded with scene textures; UINT32_MAX selects analytic sky.
    uint32_t panoramaMaterial=UINT32_MAX;
    float density=.025f, start=5.f, sunStrength=.28f;
    V3 horizon{.38f,.48f,.54f}, zenith{.12f,.32f,.52f}, sunColour{1.f,.78f,.43f};
};
inline bool finite(V3 v){return std::all_of(v.begin(),v.end(),[](float x){return std::isfinite(x);});}
inline bool colour(V3 v){return finite(v)&&std::all_of(v.begin(),v.end(),[](float x){return x>=0&&x<=1;});}
inline Config validated(Config c){
    if(!std::isfinite(c.density)||c.density<0||c.density>1||!std::isfinite(c.start)||c.start<0||c.start>120||!std::isfinite(c.sunStrength)||c.sunStrength<0||c.sunStrength>1||!colour(c.horizon)||!colour(c.zenith)||!colour(c.sunColour))throw std::invalid_argument("invalid atmosphere");
    return c;
}
inline V3 mix(V3 a,V3 b,float t){for(int i=0;i<3;++i)a[i]=a[i]+(b[i]-a[i])*t;return a;}
inline V3 skyBase(const Config& c,float rayY){return mix(c.horizon,c.zenith,std::sqrt(std::clamp(rayY,0.f,1.f)));}
inline float transmittance(const Config& c,float distance){if(!c.enabled||c.density==0)return 1.f;return std::exp(-std::min(80.f,c.density*std::max(0.f,distance-c.start)));}
inline V3 fog(const Config& c,V3 lit,V3 world,V3 eye){
    if(!c.enabled||c.density==0)return lit;
    if(!finite(world)||!finite(eye)||!finite(lit))throw std::invalid_argument("nonfinite point");
    const double x=double(world[0])-eye[0],y=double(world[1])-eye[1],z=double(world[2])-eye[2];
    const double d=std::hypot(x,y,z);if(d<=c.start||d<=1e-6)return lit;
    return mix(skyBase(c,float(y/d)),lit,transmittance(c,float(d)));
}
struct alignas(16) Tail {
    std::array<float,16> inverseViewProjection{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1}; // column major
    V4 eyeDensity{}, horizonStart{}, zenithEnabled{}, sunColourStrength{};
};
static_assert(sizeof(Tail)==128 && alignof(Tail)==16);
static_assert(offsetof(Tail,eyeDensity)==64 && offsetof(Tail,horizonStart)==80 && offsetof(Tail,zenithEnabled)==96 && offsetof(Tail,sunColourStrength)==112);
inline Tail makeTail(Config c,V3 eye,std::array<float,16> inverseVP){
    c=validated(c);if(!finite(eye)||!std::all_of(inverseVP.begin(),inverseVP.end(),[](float x){return std::isfinite(x);}))throw std::invalid_argument("invalid camera");
    Tail t;t.inverseViewProjection=inverseVP;t.eyeDensity={eye[0],eye[1],eye[2],c.density};t.horizonStart={c.horizon[0],c.horizon[1],c.horizon[2],c.start};t.zenithEnabled={c.zenith[0],c.zenith[1],c.zenith[2],c.enabled?1.f:0.f};t.sunColourStrength={c.sunColour[0],c.sunColour[1],c.sunColour[2],c.sunStrength};return t;
}
}
