#pragma once
#include <algorithm>
#include <cmath>
namespace painter::lake_r4 {
// Independent tested state model. Feed actual triangulated floor, not analytic radius.
inline constexpr float surface=-.02f;
struct State {
    bool swimming=false,diving=false,underwater=false;
    float eye=0,velocity=0,age=10,x=0,z=0;
    bool initialized=false;
    void update(float px,float pz,float floor,float landEye,float dt,bool dive,bool up,bool reset=false){
        if(!std::isfinite(px)||!std::isfinite(pz)||!std::isfinite(floor)||!std::isfinite(landEye)||!std::isfinite(dt))return;
        dt=std::clamp(dt,0.f,.05f);
        if(reset||!initialized){*this=State{};eye=landEye;initialized=true;if(reset)return;}
        const float depth=surface-floor;
        age=std::min(10.f,age+dt);
        const bool previous=swimming;
        // Separate wading and swimming. Hysteresis avoids repeated entry events.
        if(!swimming && depth>=.95f && landEye<=surface+1.05f){swimming=true;diving=false;x=px;z=pz;age=0;}
        if(swimming && depth<.75f){swimming=diving=false;}
        if(swimming && dive)diving=!diving;
        if(up||depth<.75f)diving=false;
        if(swimming){
            const float target=diving?std::max(floor+.32f,surface-1.1f):surface+.55f;
            velocity+=(target-eye)*14.f*dt;velocity*=std::exp(-7.f*dt);eye+=velocity*dt;
            // Do not allow the eye below the actual lake bed.
            eye=std::max(eye,floor+.25f);
        }else{
            velocity=0;
            // Outside water follow the ordinary jump camera exactly except for a short exit blend.
            if(previous || depth>0) eye+=(landEye-eye)*(1-std::exp(-12.f*dt));
            else eye=landEye;
        }
        if(depth>0)eye=std::max(eye,floor+.25f);
        if(!swimming && depth<=0)underwater=false;
        else if(eye<surface-.035f)underwater=true;
        else if(eye>surface+.035f)underwater=false;
    }
};
}
