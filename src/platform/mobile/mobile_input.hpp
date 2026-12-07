#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
namespace painter::mobile {
struct Vec2 { float x{},y{}; };
struct Input { float right{},forward{},lookX{},lookY{}; };
class Touch {
    struct Finger { std::int64_t id; Vec2 anchor,last; };
    std::optional<Finger> move_,look_;
    Vec2 accumulated_{};
    static bool valid(Vec2 p) { return std::isfinite(p.x)&&std::isfinite(p.y)&&p.x>=0&&p.x<=1&&p.y>=0&&p.y<=1; }
public:
    void down(std::int64_t id,Vec2 p) {
        if(!valid(p)||(move_&&move_->id==id)||(look_&&look_->id==id)) return;
        auto& slot=p.x<.5f?move_:look_;
        if(!slot) slot=Finger{id,p,p};
    }
    void motion(std::int64_t id,Vec2 p) {
        if(!valid(p)) return;
        if(move_&&move_->id==id) move_->last=p;
        if(look_&&look_->id==id) {
            accumulated_.x+=p.x-look_->last.x;
            accumulated_.y+=p.y-look_->last.y;
            accumulated_.x=std::clamp(accumulated_.x,-.5f,.5f);
            accumulated_.y=std::clamp(accumulated_.y,-.5f,.5f);
            look_->last=p;
        }
    }
    void up(std::int64_t id) {
        if(move_&&move_->id==id) move_.reset();
        if(look_&&look_->id==id) look_.reset();
    }
    void cancel() {move_.reset(); look_.reset(); accumulated_={};}
    Input consume(float aspect) {
        if(!std::isfinite(aspect)||aspect<=0||aspect>10) {cancel(); return {};}
        Input result{};
        if(move_) {
            float x=(move_->last.x-move_->anchor.x)*aspect/.14f;
            float y=(move_->anchor.y-move_->last.y)/.14f;
            const float len=std::hypot(x,y);
            if(len>.10f) {
                const float mag=std::clamp((len-.10f)/.90f,0.f,1.f);
                result.right=x/len*mag; result.forward=y/len*mag;
            }
        }
        // Units correspond to Camera::update's 0.13 degree/pixel sensitivity.
        // Logical normalized touch travel is intentionally DPI independent.
        result.lookX=accumulated_.x*aspect*480.f;
        result.lookY=accumulated_.y*480.f;
        accumulated_={};
        return result;
    }
};
}
