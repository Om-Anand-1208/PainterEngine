#include "explore.hpp"
#include "hud.hpp"
#include "walk_ground.hpp"
#include "recovery.hpp"
#include "../src/render/quality/menu_adapter.hpp"
#include <iostream>
#include <stdexcept>
using namespace painter::explore;
void req(bool x,const char* m){if(!x)throw std::runtime_error(m);}
bool near(float a,float b,float e=1e-4f){return std::abs(a-b)<e;}
struct D{std::vector<int>& a;~D(){a.push_back(2);}};struct R{std::vector<int>& a;~R(){a.push_back(1);}};
int main(){
    const auto heroWalls=m8cr3Obstacles();
    req(walkBlocked({3,0,-4},{3,0,-6},heroWalls),"hero wall must block movement");
    req(walkBlocked({-2.32f,0,-6},{-2.32f,0,-8},heroWalls),"near arch pillar must block movement");
    req(walkBlocked({5.2f,0,-2.7f},{5.2f,0,-4},heroWalls),"hero rock must block movement");
    req(walkBlocked({-.5f,0,-10.3f},{-.5f,0,-12.3f},heroWalls),"far arch pillar must block movement");
    req(!walkBlocked({-1.f,0,-6},{-1.f,0,-7.6f},heroWalls),"near arch opening must stay walkable");
    const auto jungleWalls=jungleLakeObstacles();
    req(!walkBlocked({0,0,8},{0,0,5},jungleWalls),"lake must be enterable for swimming");
    req(walkBlocked({12,0,2},{12,0,5},jungleWalls),"jungle trunk must block movement");
    req(!walkBlocked({0,0,14},{0,0,10},jungleWalls),"jungle shore spawn must be walkable");
    Touch t;t.resize(1600.f/720);auto l=t.layout();Player p({0,0,4.5f});auto initial=p.pose();
    t.setDiveEnabled(true);t.down(91,l.dive);req(t.consume().dive,"dive button must fire");req(!t.consume().dive,"dive must be edge triggered");t.up(91);t.setDiveEnabled(false);
    t.down(11,{.60f,.45f});t.down(12,{.70f,.45f});req(t.pinching(),"pinch ownership");
    t.motion(12,{.80f,.45f});auto c=t.consume();req(near(c.zoomLog,std::log(2.f))&&c.yaw==0&&c.pitch==0,"spread zoom not look");
    p.update(c,0,0);req(near(p.zoom(),2)&&near(p.verticalFov(),27.405f,.02f),"2x optical FOV");req(length(p.feet()-initial.feet)==0&&length(p.pose().eye-initial.eye)==0,"fixed eye");
    t.motion(12,{.75f,.45f});p.update(t.consume(),0,0);req(near(p.zoom(),1.5f),"continuous zoom out");
    t.motion(11,{.5f,.45f});p.update(t.consume(),0,0);req(near(p.zoom(),2.5f),"other finger motion");
    t.up(11);req(!t.pinching(),"lift one");req(t.consume().yaw==0,"no handoff jump");t.motion(12,{.76f,.45f});req(t.consume().yaw>0,"look resumes");
    t.cancel();t.down(1,l.stick);t.motion(1,{l.stick.x,l.stick.y-.1f});t.down(2,l.run);t.down(3,l.jump);t.down(4,{.60f,.45f});t.down(5,{.70f,.45f});t.motion(5,{.80f,.45f});c=t.consume();req(c.run&&c.jump&&c.forward>0&&c.zoomLog>0,"independent controls and pinch");p.update(c,.02f,0);req(p.zoom()==3&&!p.grounded(),"clamp and jump");req(!t.consume().jump,"edge triggered");
    t.cancel();req(t.consume().zoomLog==0&&!t.consume().run&&t.consume().forward==0,"cancel");float peak=p.jumpHeight();for(int i=0;i<100&&!p.grounded();++i){p.update({},.02f,0);peak=std::max(peak,p.jumpHeight());}req(near(peak,.96f,.015f)&&p.grounded(),"jump unchanged");
    t.down(1,{.60f,.45f});t.down(2,{.60001f,.45f});t.motion(2,{.60f,.45f});req(t.consume().zoomLog==0,"zero span safe");t.resize(1.f);req(!t.pinching(),"resize cancels");
    Controls reset{};reset.reset=true;p.update(reset,0,0);req(p.zoom()==1&&length(p.feet()-initial.feet)==0,"reset");
    for(float aspect:{1.f,1.33333f,2.22222f,4.f}){t.resize(aspect);for(int rot:{0,90,180,270}){Hud h(aspect,rot);h.build(t,2.37f);req(h.vertices.size()>300&&h.vertices.size()<=4096&&h.vertices.size()%3==0,"HUD budget");for(auto v:h.vertices)req(std::isfinite(v.x)&&std::abs(v.x)<=1&&std::abs(v.y)<=1,"HUD bounds");}}
    for(float aspect:{1.f,2.22222f,4.f})for(int rot:{0,90,180,270}){
        t.resize(aspect);Hud h(aspect,rot);h.build(t,3);painter::quality::overlay(h,100,60,99.9,99.9,60);
        req(h.vertices.size()<=8192,"quality overlay vertex capacity");
        painter::quality::Settings s;for(auto tier:{painter::quality::Tier::low,painter::quality::Tier::medium,painter::quality::Tier::high,painter::quality::Tier::ultra}){
            s.tier=tier;painter::quality::menu(h,s,true,true,100,99.9,99.9,60,"CHANGE FAILED");req(h.vertices.size()<=8192&&h.vertices.size()%3==0,"quality menu vertex capacity");
        }
    }
    t.resize(1600.f/720);Hud normal(t.layout().aspect,0),rotated(t.layout().aspect,90);normal.build(t,1);rotated.build(t,1);
    req(rotated.vertices[0].x==-normal.vertices[0].y && rotated.vertices[0].y==normal.vertices[0].x,"HUD rotation preserves geometry");
    auto k=hit({0,0,0},{0,0,5},{{-1,-1,2},{1,1,3}},0);req(k&&near(*k,.4f),"obstruction");Triangle ground{{-1,0,-1},{1,0,-1},{-1,0,1}};req(floorAt({-.5f,0,-.5f},std::span(&ground,1),0).value()==0,"floor");req(!floorAt({2,0,2},std::span(&ground,1),0),"outside floor");req(!hit({3,0,0},{3,0,5},{{-1,-1,2},{1,1,3}},0),"ray misses box");Box wall{{-.5f,0,1},{.5f,2,2}};req(walkBlocked({0,0,0},{0,0,3},std::span(&wall,1)),"walk block");req(!walkBlocked({2,0,0},{2,0,3},std::span(&wall,1)),"walk clear");
    std::vector<int> order;{Session<D,R> s;s.rebuild([&]{return std::unique_ptr<D>(new D{order});},[&](D&){return std::unique_ptr<R>(new R{order});});s.reset();req(order==std::vector<int>{1,2},"recovery order");try{s.rebuild([&]{return std::unique_ptr<D>(new D{order});},[](D&)->std::unique_ptr<R>{throw std::runtime_error("injected");});}catch(const std::runtime_error&){}req(!s&&order.back()==2,"failed rebuild cleanup");}Retry retry;retry.lost(1);req(!retry.ready(1.1,true)&&retry.ready(1.3,true)&&!retry.ready(2,false),"retry");for(int i=0;i<4;++i)retry.lost(2);req(retry.exhausted(),"bounded retry");retry.stable();req(retry.ready(0,true),"retry reset");
    std::cout<<"PASS pinch, continuous optical FOV, multitouch, jump, HUD, collision and recovery\n";
}
