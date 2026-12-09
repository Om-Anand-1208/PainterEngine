#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <span>
#include <vector>
namespace painter::explore {
struct V2 {float x{},y{};};
struct V3 {float x{},y{},z{}; V3 operator+(V3 b)const{return{x+b.x,y+b.y,z+b.z};} V3 operator-(V3 b)const{return{x-b.x,y-b.y,z-b.z};} V3 operator*(float s)const{return{x*s,y*s,z*s};}};
inline bool finite(V2 p){return std::isfinite(p.x)&&std::isfinite(p.y);}
inline bool finite(V3 p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
inline float length(V3 p){return std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);}
inline constexpr float pi=3.14159265359f;
inline constexpr float baseFov=52.f;
// Optical magnification is the ratio of projection scales, not a ratio of angles.
inline float fovForZoom(float step){
    if(!std::isfinite(step)||step<=1)return baseFov;
    return 2.f*std::atan(std::tan(baseFov*pi/360.f)/std::clamp(step,1.f,3.f))*180.f/pi;
}
struct Box {V3 lo,hi;};
inline std::optional<float> hit(V3 a,V3 b,Box box,float pad=.12f){
    float lo=0,hi=1; V3 d=b-a;
    std::array<float,3> av{a.x,a.y,a.z},dv{d.x,d.y,d.z},mn{box.lo.x-pad,box.lo.y-pad,box.lo.z-pad},mx{box.hi.x+pad,box.hi.y+pad,box.hi.z+pad};
    for(int i=0;i<3;++i){if(std::abs(dv[i])<1e-7f){if(av[i]<mn[i]||av[i]>mx[i])return {};continue;}
        float t=(mn[i]-av[i])/dv[i],u=(mx[i]-av[i])/dv[i];if(t>u)std::swap(t,u);lo=std::max(lo,t);hi=std::min(hi,u);if(lo>hi)return {};}
    return lo;
}
struct Controls {float right{},forward{},yaw{},pitch{};float zoomLog{};bool run{},reset{},jump{},dive{};};
struct Layout {float aspect=2.222222f; V2 stick{.13f,.76f};float radius=.15f; V2 reset{.72f,.23f},run{.88f,.76f},jump{.75f,.76f},dive{.63f,.76f};float button=.073f;
    float distance(V2 a,V2 b) const{return std::hypot((a.x-b.x)*aspect,a.y-b.y);}
};
class Touch {
    struct Finger{int64_t id;V2 last;}; std::optional<Finger> move_,look_,pinch_,run_,reset_,jump_,dive_;
    V2 axes_{},lookDelta_{};float zoomLog_{};bool resetPending_{},jumpPending_{},divePending_{},diveEnabled_{};Layout layout_{};
    bool owns(int64_t id)const{for(auto* f:{&move_,&look_,&pinch_,&run_,&reset_,&jump_,&dive_})if(*f&&(*f)->id==id)return true;return false;}
    void stick(V2 p){float x=(p.x-layout_.stick.x)*layout_.aspect/layout_.radius,y=(layout_.stick.y-p.y)/layout_.radius;float l=std::hypot(x,y);if(l<=.10f){axes_={};return;}float m=std::clamp((l-.10f)/.90f,0.f,1.f);axes_={x/l*m,y/l*m};}
    // A physical separation relative to display height avoids division by zero.
    static constexpr float minSpan=.025f;
    void pinchMotion(float previous){
        const float next=layout_.distance(look_->last,pinch_->last);
        if(previous>=minSpan && next>=minSpan)
            zoomLog_=std::clamp(zoomLog_+std::log(next/previous),-std::log(3.f),std::log(3.f));
    }
    static bool valid(V2 p){return finite(p)&&p.x>=0&&p.x<=1&&p.y>=0&&p.y<=1;}
public:
    void resize(float aspect){cancel();if(std::isfinite(aspect)&&aspect>=1&&aspect<=4){layout_.aspect=aspect;layout_.stick.x=std::max(.13f,.16f/aspect);layout_.jump.x=std::min(.75f,.88f-.16f/aspect);}}
    const Layout& layout()const{return layout_;} V2 axes()const{return axes_;} bool running()const{return bool(run_);}
    void setDiveEnabled(bool enabled){diveEnabled_=enabled;if(!enabled){dive_.reset();divePending_=false;}}
    bool diveEnabled()const{return diveEnabled_;}
    void down(int64_t id,V2 p){if(!valid(p)||owns(id))return;auto f=Finger{id,p};
        if(layout_.distance(p,layout_.reset)<=layout_.button){if(!reset_){reset_=f;resetPending_=true;}return;}
        if(diveEnabled_ && layout_.distance(p,layout_.dive)<=layout_.button){if(!dive_){dive_=f;divePending_=true;}return;}
        if(layout_.distance(p,layout_.jump)<=layout_.button){if(!jump_){jump_=f;jumpPending_=true;}return;}
        if(layout_.distance(p,layout_.run)<=layout_.button){if(!run_)run_=f;return;}
        if(layout_.distance(p,layout_.stick)<=layout_.radius*1.25f){if(!move_){move_=f;stick(p);}return;}
        // Only free camera-zone fingers join the gesture. Buttons and movement
        // retain ownership until release, even if dragged into the camera zone.
        if(p.x>.42f){
            if(!look_)look_=f;
            else if(!pinch_){pinch_=f;lookDelta_={};}
        }
    }
    bool pinching()const{return bool(look_&&pinch_);}
    void motion(int64_t id,V2 p){
        if(!valid(p))return;
        if(move_&&move_->id==id){stick(p);return;}
        if(pinching() && (look_->id==id||pinch_->id==id)){
            const float previous=layout_.distance(look_->last,pinch_->last);
            (look_->id==id?look_:pinch_)->last=p;
            pinchMotion(previous);return;
        }
        if(look_&&look_->id==id){
            lookDelta_.x=std::clamp(lookDelta_.x+(p.x-look_->last.x)*layout_.aspect,-.5f,.5f);
            lookDelta_.y=std::clamp(lookDelta_.y+p.y-look_->last.y,-.5f,.5f);look_->last=p;
        }
    }
    void up(int64_t id){
        if(move_&&move_->id==id){move_.reset();axes_={};}
        if(look_&&look_->id==id){look_=pinch_;pinch_.reset();lookDelta_={};}
        else if(pinch_&&pinch_->id==id){pinch_.reset();lookDelta_={};}
        for(auto* f:{&run_,&reset_,&jump_,&dive_})if(*f&&(*f)->id==id)f->reset();
    }
    void cancel(){move_.reset();look_.reset();pinch_.reset();run_.reset();reset_.reset();jump_.reset();dive_.reset();axes_={};lookDelta_={};zoomLog_=0;resetPending_=jumpPending_=divePending_=false;}
    Controls consume(){Controls c{axes_.x,axes_.y,lookDelta_.x*2.2f,-lookDelta_.y*2.2f,zoomLog_,bool(run_),resetPending_,jumpPending_,divePending_};lookDelta_={};zoomLog_=0;resetPending_=jumpPending_=divePending_=false;return c;}
};
struct Pose {V3 feet{},eye{},target{};float yaw{};};
class Player {
    V3 spawn_,feet_;float yaw_=0,pitch_=0,speed_=0;
    float groundY_{},jumpHeight_{},verticalVelocity_{}; bool grounded_{true};
    float zoom_=1;
public:
    explicit Player(V3 spawn={0,0,0}):spawn_(spawn),feet_(spawn),groundY_(spawn.y){}
    float zoom()const{return zoom_;} float verticalFov()const{return fovForZoom(zoom_);} V3 feet()const{return feet_;}
    float groundHeight()const{return groundY_;} float jumpHeight()const{return jumpHeight_;}
    float verticalVelocity()const{return verticalVelocity_;} bool grounded()const{return grounded_;}
    void setGroundHeight(float y){if(std::isfinite(y)){groundY_=y;feet_.y=y+jumpHeight_;}}
    void resolveFeet(V3 resolved,bool blocked=false){if(finite(resolved))feet_=resolved;if(blocked)speed_=0;}
    void update(Controls c,float dt,float floorY){
        if(c.reset){feet_=spawn_;yaw_=pitch_=speed_=jumpHeight_=verticalVelocity_=0;groundY_=spawn_.y;grounded_=true;zoom_=1;return;}
        if(!std::isfinite(dt)||!std::isfinite(floorY)||!std::isfinite(c.yaw)||!std::isfinite(c.pitch)||!std::isfinite(c.right)||!std::isfinite(c.forward))return;
        if(std::isfinite(c.zoomLog))zoom_=std::clamp(zoom_*std::exp(std::clamp(c.zoomLog,-2.f,2.f)),1.f,3.f);
        dt=std::clamp(dt,0.f,.05f);
        groundY_=floorY;
        if(c.jump && grounded_){verticalVelocity_=4.8f;grounded_=false;}
        if(!grounded_){
            jumpHeight_+=verticalVelocity_*dt - 6.f*dt*dt;
            verticalVelocity_-=12.f*dt;
            if(jumpHeight_<=0 && verticalVelocity_<=0){jumpHeight_=0;verticalVelocity_=0;grounded_=true;}
        }
        // Reduced angular sensitivity when zoomed; movement and jump remain unchanged.
        yaw_=std::remainder(yaw_+c.yaw/float(zoom_),2*pi);pitch_=std::clamp(pitch_+c.pitch/float(zoom_),-1.15f,1.15f);
        V3 f{std::sin(yaw_),0,-std::cos(yaw_)},r{std::cos(yaw_),0,std::sin(yaw_)};V3 move=f*c.forward+r*c.right;float m=length(move);if(m>1)move=move*(1/m);
        speed_=std::min(m,1.f)*(c.run?4.5f:2.4f);feet_=feet_+move*((c.run?4.5f:2.4f)*dt);feet_.y=groundY_+jumpHeight_;
    }
    Pose pose()const{
        V3 f{std::sin(yaw_)*std::cos(pitch_),std::sin(pitch_),-std::cos(yaw_)*std::cos(pitch_)};
        auto eye=feet_+V3{0,1.65f,0};return {feet_,eye,eye+f,yaw_};
    }
};
}
