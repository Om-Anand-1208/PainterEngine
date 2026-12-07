#include "platform/mobile/mobile_input.hpp"
#include "platform/mobile/frame_stats.hpp"
#include "scene/Camera.hpp"
#include <cassert>
#include <iostream>
#include <limits>
using namespace painter::mobile;
int main(){
    Touch t;
    t.down(1,{.2f,.5f}); t.down(2,{.7f,.5f});
    t.motion(1,{.2f,.3f}); t.motion(2,{.8f,.6f});
    auto a=t.consume(2.f);
    assert(a.forward>.99f && std::abs(a.right)<1e-6f);
    assert(std::abs(a.lookX-96)<1e-3f && std::abs(a.lookY-48)<1e-3f);
    auto b=t.consume(2.f); assert(b.lookX==0&&b.lookY==0&&b.forward>.99f);
    t.down(3,{.1f,.5f}); t.motion(3,{.4f,.2f});
    assert(t.consume(2.f).forward>.99f);
    t.up(1); assert(t.consume(2.f).forward==0);
    t.motion(2,{.9f,.7f}); t.cancel();
    assert(t.consume(2.f).lookX==0);
    t.down(4,{.2f,.5f}); t.motion(4,{.21f,.5f}); assert(t.consume(1.f).right==0);
    t.motion(4,{.5f,.1f}); a=t.consume(2.f);
    assert(std::abs(std::hypot(a.right,a.forward)-1)<1e-5f);
    t.cancel();
    t.down(5,{std::numeric_limits<float>::quiet_NaN(),.5f});
    assert(t.consume(2).right==0);
    auto s=summarize({10,20,30,40},33.333);
    assert(s.count==4&&s.median==25&&s.p95==40&&s.missFraction==.25);
    PresentIntervals p(3); p.presented(100); p.presented(120);
    p.resetClock();p.presented(1000);p.presented(1030);p.presented(1060);p.presented(1090);
    assert((p.samples()==std::vector<double>{20,30,30}));
    p.clearSamples();p.presented(1120);assert((p.samples()==std::vector<double>{30}));
    bool failed=false; try{summarize({-1},33);}catch(const std::invalid_argument&){failed=true;}assert(failed);
    failed=false;try{p.presented(2);}catch(const std::invalid_argument&){failed=true;}assert(failed);
    Camera camera; camera.setView({0,0,0},{0,0,-1});
    CameraInput input; input.analog=true; input.movement={.5f,0,0}; camera.update(input,.05f);
    assert(std::abs(glm::length(camera.position())-.1f)<1e-5f);
    camera.setView({0,0,0},{0,0,-1}); input.analog=false; camera.update(input,.05f);
    assert(std::abs(glm::length(camera.position())-.2f)<1e-5f);
    std::cout<<"PASS: touch ownership, dead zone, normalization, cancellation, frame statistics and pause exclusion\n";
}
