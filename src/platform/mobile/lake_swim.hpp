#pragma once
#include "explore.hpp"
namespace painter::explore {
// A bounded character controller for one elliptical lake; this is not a fluid solver.
class LakeSwim {
    bool swimming_{},diving_{};
    float eyeY_{.53f},velocity_{},splashAge_{10.f};
    V2 splash_{};
    static float smooth(float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);}
public:
    static constexpr float surface=-.02f;
    static float radius(V3 p){return std::hypot(p.x/8.f,p.z/6.6f);}
    static bool contains(V3 p){return finite(p) && radius(p)<.995f;}
    static float bedHeight(V3 p){return -.14f-2.8f*(1.f-smooth((radius(p)-.68f)/.32f));}
    bool swimming()const{return swimming_;} bool diving()const{return diving_;}
    bool underwater()const{return swimming_ && eyeY_<surface-.03f;}
    float eyeY()const{return eyeY_;} float splashAge()const{return splashAge_;} V2 splashPosition()const{return splash_;}
    void update(V3 position,float dt,bool dive,bool surfaceRequest,bool reset=false){
        if(!finite(position)||!std::isfinite(dt))return;dt=std::clamp(dt,0.f,.05f);
        if(reset){swimming_=diving_=false;velocity_=0;eyeY_=.53f;splashAge_=10;return;}
        const bool inside=contains(position);
        if(inside&&!swimming_){swimming_=true;diving_=false;eyeY_=surface+.55f;velocity_=0;splash_={position.x,position.z};splashAge_=0;}
        if(!inside&&swimming_){swimming_=diving_=false;velocity_=0;}
        splashAge_=std::min(10.f,splashAge_+dt);
        if(!swimming_)return;
        if(dive)diving_=!diving_;if(surfaceRequest)diving_=false;
        float target=diving_?std::max(bedHeight(position)+.4f,surface-1.1f):surface+.55f;
        velocity_+=(target-eyeY_)*9.f*dt;velocity_*=std::exp(-4.f*dt);eyeY_+=velocity_*dt;
        eyeY_=std::clamp(eyeY_,bedHeight(position)+.25f,surface+.7f);
    }
};
}
