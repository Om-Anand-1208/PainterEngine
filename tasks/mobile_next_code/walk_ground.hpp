#pragma once
#include "explore.hpp"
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
}
