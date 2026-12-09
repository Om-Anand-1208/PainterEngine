#pragma once
#include <array>
#include <cmath>
#include <algorithm>
#include <cstdint>
namespace painter::lake_r4 {
struct Droplet {float x{},y{},z{},vx{},vy{},vz{},age{},life{};};
// Bounded deterministic effect, not a fluid solver. No heap allocation per event/frame.
struct Splash {
    std::array<Droplet,48> particles{};
    unsigned cursor=0;uint32_t rng=0x82a913u;
    float random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)/16777216.f;}
    void emit(float x,float z,float surfaceY,float strength){
        if(!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(surfaceY)||!std::isfinite(strength))return;
        strength=std::clamp(strength,0.f,1.f);if(strength<.05f)return;
        unsigned count=unsigned(8+16*strength);
        for(unsigned i=0;i<count;++i){float a=random()*6.2831853f,r=.35f+1.35f*random();
            auto& p=particles[cursor++%particles.size()];p={x+.07f*std::cos(a),surfaceY+.03f,z+.07f*std::sin(a),r*std::cos(a)*strength,1.0f+2.4f*random()*strength,r*std::sin(a)*strength,0,.35f+.45f*random()};}
    }
    void update(float dt,float surfaceY){
        if(!std::isfinite(dt)||!std::isfinite(surfaceY))return;
        dt=std::clamp(dt,0.f,.05f);
        for(auto& p:particles){if(p.life<=0||p.age>=p.life)continue;p.age+=dt;p.x+=p.vx*dt;p.y+=p.vy*dt-4.905f*dt*dt;p.z+=p.vz*dt;p.vy-=9.81f*dt;if(p.y<=surfaceY&&p.vy<0)p.age=p.life;}
    }
    unsigned active()const{unsigned n=0;for(auto p:particles)n+=p.life>0&&p.age<p.life;return n;}
    void clear(){particles={};cursor=0;}
};
}
