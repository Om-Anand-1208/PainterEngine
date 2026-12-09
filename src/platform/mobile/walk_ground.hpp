#pragma once
#include "explore.hpp"
#include "jungle_r4_placements.hpp"
namespace painter::explore {
struct Triangle { V3 a,b,c; };
// Query explicitly designated walkable ground only; not arbitrary roofs or furniture.
// Input is world-space y-up triangles, validated once at scene creation.
inline std::optional<float> floorAt(V3 p,std::span<const Triangle> surfaces,float referenceY,float stepUp=.28f,float stepDown=.40f){
    std::optional<float> best;
    for(const auto& t:surfaces){
        float ux=t.b.x-t.a.x,uz=t.b.z-t.a.z,vx=t.c.x-t.a.x,vz=t.c.z-t.a.z;
        float den=ux*vz-uz*vx;if(std::abs(den)<1e-8f)continue;
        float dx=p.x-t.a.x,dz=p.z-t.a.z,u=(dx*vz-dz*vx)/den,v=(ux*dz-uz*dx)/den;
        if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
        float y=t.a.y+u*(t.b.y-t.a.y)+v*(t.c.y-t.a.y);
        if(!std::isfinite(y)||y>referenceY+stepUp||y<referenceY-stepDown)continue;
        if(!best||y>*best)best=y;
    }
    return best;
}
inline bool walkBlocked(V3 from,V3 to,std::span<const Box> walls,float radius=.20f){
    // Swept horizontal capsule approximation: test a segment at hip height against
    // padded authored obstacles. Deliberately conservative; not a physics engine.
    from.y+=.75f;to.y+=.75f;for(auto box:walls)if(hit(from,to,box,radius))return true;return false;
}
// Conservative collisions for the M8C-R3 corner's authored solid geometry.
// Arch openings remain traversable; the pool is blocked because swimming is absent.
inline std::array<Box,12> m8cr3Obstacles(){
    return {{{{1,0,-5.4f},{5.9f,4,-4.7f}},
        {{-2.60f,0,-7.2f},{-2.10f,2.6f,-6.4f}},{{.10f,0,-7.2f},{.55f,2.6f,-6.4f}},
        {{-5.8f,-1,-8.1f},{-3.4f,3,-2.7f}},{{-6,0,-9},{-2.1f,2.2f,-8.4f}},
        {{-4.05f,0,-11.75f},{-3.55f,4,-11.05f}},{{-.75f,0,-11.75f},{-.25f,4,-11.05f}},
        {{-.11f,0,-8.45f},{.65f,1.2f,-7.75f}},{{4.84f,0,-3.75f},{5.58f,1.2f,-3.06f}},
        {{-6.2f,0,-13},{-5.9f,3,6}},{{5.9f,0,-13},{6.2f,3,6}},{{-6,0,-13.2f},{6,3,-12.9f}}}};
}
inline std::vector<Box> jungleLakeObstacles(){
    std::vector<Box> boxes{{{-19.2f,-1,-19.2f},{-18.8f,10,19.2f}},{{18.8f,-1,-19.2f},{19.2f,10,19.2f}},
        {{-19.2f,-1,-19.2f},{19.2f,10,-18.8f}},{{-19.2f,-1,18.8f},{19.2f,10,19.2f}}};
    constexpr std::array<V2,27> trees{{{-11,-10},{-12,-2},{-12,5},{-12,11},{-7,-12},{-1,-13},{5,-12},{11,-10},{12,-3},{12,4},{11,10},{-6,12},{6,12},{-15,-14},{-15,-5},{-15,8},{0,-16},{8,-15},{15,-12},{15,1},{15,12},{-8,-8.7f},{-5,-9},{-2.5f,-9.2f},{2,-9.5f},{5,-8.9f},{8,-9.2f}}};
    for(auto p:trees) boxes.push_back({{p.x-.55f,-1,p.y-.55f},{p.x+.55f,10,p.y+.55f}});
    for(auto p:std::array<V2,6>{{{-12.02f,-6},{-9.98f,-6},{9.13f,-8.5f},{10.87f,-8.5f},{11.29f,8},{12.71f,8}}})
        boxes.push_back({{p.x-.25f,-1,p.y-.35f},{p.x+.25f,10,p.y+.35f}});
    return boxes;
}
inline std::vector<Box> jungleR4Obstacles(){
    auto boxes=jungleLakeObstacles();
    boxes.erase(boxes.begin()+4,boxes.begin()+4+27);
    for(float x:{-1.48f,1.48f}) boxes.push_back({{x-.38f,-2,-10.98f},{x+.38f,12,-10.02f}});
    for(auto p:jungleR4Trees) boxes.push_back({{p[0]-p[2],-4,p[1]-p[2]},{p[0]+p[2],20,p[1]+p[2]}});
    return boxes;
}

}
