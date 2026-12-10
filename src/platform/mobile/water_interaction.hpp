#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace painter::water {
inline constexpr float surface=-.02f;
inline constexpr float lifetime=3.f;
struct Ripple {float x{},z{},age{lifetime},strength{};};
enum class Event {none,impact,wade,stroke};
struct Update {Event event{Event::none};float strength{};};
// Bounded visual response to a character, not a fluid solver.
class Interaction {
 std::array<Ripple,4> ripples_{};std::size_t cursor_{};float cooldown_{};
 void emit(float x,float z,float strength){ripples_[cursor_++%ripples_.size()]={x,z,0.f,std::clamp(strength,0.f,1.f)};}
public:
 const auto& ripples()const{return ripples_;}
 void clear(){ripples_={};cursor_=0;cooldown_=0;}
 Update update(float dt,float x,float z,float previousY,float feetY,float floorY,float horizontalSpeed,float downwardSpeed,bool swimming,bool underwater,bool reset=false){
  if(reset){clear();return {};}
  if(!std::isfinite(dt)||!std::isfinite(x)||!std::isfinite(z)||!std::isfinite(previousY)||!std::isfinite(feetY)||!std::isfinite(floorY)||!std::isfinite(horizontalSpeed)||!std::isfinite(downwardSpeed))return {};
  dt=std::clamp(dt,0.f,.05f);cooldown_=std::max(0.f,cooldown_-dt);
  for(auto& r:ripples_)r.age=std::min(lifetime,r.age+dt);
  horizontalSpeed=std::clamp(horizontalSpeed,0.f,6.f);downwardSpeed=std::clamp(downwardSpeed,0.f,8.f);
  const bool wet=floorY<surface && feetY<=surface;
  if(wet && previousY>surface && !underwater){
   float strength=std::clamp(.12f+.12f*horizontalSpeed+.16f*downwardSpeed,.12f,1.f);
   emit(x,z,strength);cooldown_=.65f;return {Event::impact,strength};
  }
  if(wet && !underwater && horizontalSpeed>.2f && cooldown_<=0.f){
   float strength=std::clamp((swimming?.16f:.09f)+.06f*horizontalSpeed,.1f,.45f);
   emit(x,z,strength);cooldown_=swimming?.8f:.55f;return {swimming?Event::stroke:Event::wade,strength};
  }
  return {};
 }
};
}
