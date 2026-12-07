#include "scene/Atmosphere.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace m8a;
int main(){
    Config c;V3 lit{.2f,.3f,.1f},eye{0,0,0};assert(fog(c,lit,{0,0,100},eye)==lit);
    c.enabled=true;assert(fog(c,lit,{0,0,1},eye)==lit);assert(fog(c,lit,eye,eye)==lit);
    assert(transmittance(c,6)>transmittance(c,10));assert(transmittance(c,10)>transmittance(c,30));
    const float d=c.start+1/c.density;assert(std::abs(transmittance(c,d)-std::exp(-1.f))<1e-6);
    assert(skyBase(c,0)==c.horizon);auto zen=skyBase(c,1);for(int i=0;i<3;++i)assert(std::abs(zen[i]-c.zenith[i])<1e-6);
    auto far=fog(c,lit,{0,0,10000},eye);for(int i=0;i<3;++i)assert(std::abs(far[i]-c.horizon[i])<1e-6);
    auto a=fog(c,lit,{2,3,10},eye),b=fog(c,lit,{12,23,40},{10,20,30});for(int i=0;i<3;++i)assert(std::abs(a[i]-b[i])<1e-6);
    auto t=makeTail(c,eye,Tail{}.inverseViewProjection);assert(t.zenithEnabled[3]==1);
    c.density=0;assert(fog(c,lit,{0,0,100},eye)==lit);
    c.density=-.1f;try{validated(c);assert(false);}catch(const std::invalid_argument&){}
    c.density=std::numeric_limits<float>::quiet_NaN();try{validated(c);assert(false);}catch(const std::invalid_argument&){}
    std::cout<<"PASS: std140 offsets, off/zero density, start distance, exponential attenuation, sky endpoints, translation invariance, invalid config\n";
}
