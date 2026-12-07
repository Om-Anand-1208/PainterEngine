#include "explore.hpp"
#include "hud.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace painter::explore;
void require(bool ok,const char* message) { if (!ok) throw std::runtime_error(message); }
int main() {
    Touch touch; touch.resize(2.222222f); auto l=touch.layout();
    touch.down(1,l.stick); touch.motion(1,{l.stick.x,l.stick.y-.1f});
    touch.down(2,l.run); touch.down(3,l.jump);
    auto c=touch.consume();
    require(c.jump && c.run && c.forward>0,"simultaneous jump, run and movement");
    require(!touch.consume().jump,"jump must be edge-triggered");
    touch.up(3); touch.down(3,l.jump); require(touch.consume().jump,"new press must trigger jump");
    touch.cancel(); require(!touch.consume().jump && !touch.consume().run,"cancel clears input");
    Player p({0,2,0}); Controls jump{}; jump.jump=true; p.update(jump,.02f,2);
    require(!p.grounded() && p.feet().y>2 && p.verticalVelocity()>0,"jump takeoff");
    float peak=p.jumpHeight();
    for(int i=0;i<19;++i) { p.update({},.02f,p.groundHeight()); peak=std::max(peak,p.jumpHeight()); }
    require(std::abs(peak-.96f)<.015f,"expected ballistic apex");
    float velocity=p.verticalVelocity(); p.update(jump,.02f,p.groundHeight());
    require(p.verticalVelocity()<velocity,"airborne taps must not retrigger");
    p.setGroundHeight(2.1f); require(std::abs(p.feet().y-(2.1f+p.jumpHeight()))<1e-5f,"ground step preserves jump height");
    for(int i=0;i<100 && !p.grounded();++i) p.update({},.02f,p.groundHeight());
    require(p.grounded() && p.jumpHeight()==0 && std::abs(p.feet().y-2.1f)<1e-5f,"landing on ground");
    p.update(jump,.02f,p.groundHeight()); require(!p.grounded(),"jump after landing");
    Controls reset{};reset.reset=true;p.update(reset,.02f,p.groundHeight());
    require(p.grounded() && p.jumpHeight()==0 && p.verticalVelocity()==0 && p.feet().y==2,"reset cancels jump");
    Hud hud(l.aspect); hud.build(touch,View::third);
    require(hud.vertices.size()<=4096 && hud.vertices.size()%3==0,"HUD fits per-frame buffer");
    for (auto v:hud.vertices) require(std::isfinite(v.x) && std::abs(v.x)<=1 && std::abs(v.y)<=1,"HUD on screen");
    std::cout << "PASS jump input, apex, air retrigger, ground step, landing, reset and HUD\n";
}
