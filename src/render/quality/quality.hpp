#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string_view>
namespace painter::quality {
enum class Tier : unsigned { low, medium, high, ultra };
struct Preset { unsigned scalePercent, shadowSize; bool clouds, water; };
// Water is a scene feature. Turning off its animation retains its opaque fallback.
inline constexpr std::array<Preset,4> presets{{{65,512,false,false},{80,512,true,true},{100,1024,true,true},{100,2048,true,true}}};
inline constexpr std::array<std::string_view,4> names{"low","medium","high","ultra"};
inline constexpr Preset get(Tier tier) { return presets.at(static_cast<unsigned>(tier)); }
inline Tier parse(std::string_view s) { for(unsigned i=0;i<names.size();++i) if(s==names[i])return static_cast<Tier>(i); throw std::invalid_argument("unknown quality"); }
struct Extent { uint32_t width,height; friend bool operator==(Extent,Extent)=default; };
inline Extent scaled(Extent e,unsigned percent) {
    if(!e.width||!e.height||percent<50||percent>100)throw std::invalid_argument("invalid extent/scale");
    auto f=[percent](uint32_t v){return uint32_t(std::max<uint64_t>(1,(uint64_t(v)*percent+50)/100));};
    return {f(e.width),f(e.height)};
}
struct Settings {Tier tier=Tier::medium; unsigned fps=30; bool automatic=false, overlay=true; friend bool operator==(Settings,Settings)=default;};
inline Settings validate(Settings s){ (void)get(s.tier); if(s.fps!=30&&s.fps!=60)throw std::invalid_argument("invalid frame cap");return s; }
// Adaptive resolution only: never allocate resources in a timing callback.
// Evaluate nonoverlapping >=120 valid render intervals; reset after recovery/preset changes.
class Adaptive {
    unsigned scale_, ceiling_, bad_=0, good_=0; double lastChange_=-1000, lastObservation_=-1;
public:
    explicit Adaptive(unsigned initial):scale_(initial),ceiling_(initial){if(initial<50||initial>100)throw std::invalid_argument("scale");}
    unsigned scale()const{return scale_;}
    std::optional<unsigned> observe(double now,double p95,unsigned n,unsigned fps,int thermal,bool focused){
        if(!std::isfinite(now)||!std::isfinite(p95)||now<lastObservation_||p95<=0||n<120||!focused||thermal<0||(fps!=30&&fps!=60)){bad_=good_=0;return {};}
        lastObservation_=now; const double budget=1000.0/fps;
        // Severe thermal status is a stop/pause decision for caller, not permission to keep running.
        if(thermal>=3){bad_=good_=0;return {};}
        if(p95>budget*1.05||thermal==2){++bad_;good_=0;}else if(p95<budget*.80&&thermal==0){++good_;bad_=0;}else bad_=good_=0;
        if(now-lastChange_<10)return {};
        unsigned next=scale_;
        if(bad_>=2)next=std::max(50u,scale_-std::min(5u,scale_-50));
        else if(good_>=6)next=std::min(ceiling_,scale_+5);
        if(next==scale_)return {};
        scale_=next;lastChange_=now;bad_=good_=0;return next;
    }
};
// Native overlay layout in normalized logical landscape coordinates. Capture all fingers
// while open; caller cancels gameplay ownership at open/close and ignores held fingers.
enum class Action { none, open, close, low, medium, high, ultra, fps30, fps60, overlay, automatic };
inline Action hit(float x,float y,bool open) {
    if(!std::isfinite(x)||!std::isfinite(y)||x<0||x>1||y<0||y>1)return Action::none;
    auto box=[&](float l,float t,float r,float b){return x>=l&&x<r&&y>=t&&y<b;};
    if(!open)return box(.61f,.15f,.68f,.25f)?Action::open:Action::none;
    if(box(.77f,.13f,.84f,.23f))return Action::close;
    for(unsigned i=0;i<4;++i){float l=.18f+i*.16f;if(box(l,.32f,l+.14f,.45f))return static_cast<Action>(static_cast<unsigned>(Action::low)+i);}
    if(box(.18f,.52f,.35f,.64f))return Action::fps30;
    if(box(.37f,.52f,.54f,.64f))return Action::fps60;
    if(box(.18f,.72f,.43f,.84f))return Action::overlay;
    if(box(.46f,.72f,.76f,.84f))return Action::automatic;
    return Action::none;
}
inline Settings apply(Settings s,Action a){switch(a){case Action::low:case Action::medium:case Action::high:case Action::ultra:s.tier=static_cast<Tier>(static_cast<unsigned>(a)-static_cast<unsigned>(Action::low));break;case Action::fps30:s.fps=30;break;case Action::fps60:s.fps=60;break;case Action::overlay:s.overlay=!s.overlay;break;case Action::automatic:s.automatic=!s.automatic;break;default:break;}return validate(s);}
}
