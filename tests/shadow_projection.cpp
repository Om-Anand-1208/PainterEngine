#include "scene/ShadowProjection.hpp"
#include <glm/ext/matrix_transform.hpp>
#include <iostream>
int main() {
    try {
        MeshRegistry registry; registry.add(makeMesh(Shape::Cube),"cube");
        DrawItem item{0,{glm::scale(glm::translate(glm::mat4(1),glm::vec3(2,1,-3)),glm::vec3(2,3,4)),glm::vec4(1)},0};
        for(auto light : {glm::vec3(0,1,0),glm::vec3(-.5,.85,.45)}) {
            auto m=shadowProjection(registry,std::span(&item,1),light);
            for(int c=0;c<8;++c) {
                glm::vec4 p(c&1?.5f:-.5f,c&2?.5f:-.5f,c&4?.5f:-.5f,1);
                auto q=m*item.object.model*p; q/=q.w;
                if(q.x < -1 || q.x > 1 || q.y < -1 || q.y > 1 || q.z < 0 || q.z > 1) throw std::runtime_error("Corner outside light clip");
            }
            if (m!=shadowProjection(registry,std::span(&item,1),light)) throw std::runtime_error("Projection unstable");
        }
        bool rejected=false;
        try { (void)shadowProjection(registry,{},glm::vec3(0,1,0)); } catch(const std::invalid_argument&) { rejected=true; }
        if(!rejected) throw std::runtime_error("Empty shadow scene accepted");
        rejected=false;
        try { (void)shadowProjection(registry,std::span(&item,1),glm::vec3(0)); } catch(const std::invalid_argument&) { rejected=true; }
        if(!rejected) throw std::runtime_error("Zero light direction accepted");
        item.object.model[3][0]=1e10f;
        rejected=false;
        try { (void)shadowProjection(registry,std::span(&item,1),glm::vec3(0,1,0)); } catch(const std::invalid_argument&) { rejected=true; }
        if(!rejected) throw std::runtime_error("Extreme shadow bounds accepted");
        std::cout << "fitted projection and near-axis checks passed\n";
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
