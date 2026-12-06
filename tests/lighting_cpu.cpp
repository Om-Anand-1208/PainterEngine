#include "scene/Lighting.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <iostream>
#include <limits>
int main() {
    try {
        auto test=validatedLight({{0,0,4},{.1f,.2f,.3f},{.6f,.4f,.2f}});
        if (glm::length(test.direction-glm::vec3(0,0,1))>1e-6f) throw std::runtime_error("direction");
        auto lambert=[&](glm::vec3 n){ return glm::max(glm::dot(n,test.direction),0.0f); };
        if (lambert({0,0,1})!=1 || lambert({1,0,0})!=0 || lambert({0,0,-1})!=0) throw std::runtime_error("lambert");
        auto model=glm::rotate(glm::mat4(1),glm::radians(60.0f),glm::vec3(0,1,0));
        model=glm::scale(model,glm::vec3(2,.5f,3));
        auto normal=glm::normalize(glm::transpose(glm::inverse(glm::mat3(model)))*glm::vec3(0,0,1));
        if (std::abs(glm::dot(normal,test.direction)-.5f)>1e-5f) throw std::runtime_error("normal transform");
        for (int i=0;i<4;++i) {
            LightConfig invalid;
            if(i==0) invalid.direction={0,0,0};
            if(i==1) invalid.direction.x=std::numeric_limits<float>::quiet_NaN();
            if(i==2) invalid.ambient.x=-1;
            if(i==3) invalid.direct.x=2;
            bool rejected=false;
            try { (void)validatedLight(invalid); } catch(const std::invalid_argument&) { rejected=true; }
            if(!rejected) throw std::runtime_error("invalid light accepted");
        }
        std::cout << "Light layout, direction, Lambert and inverse-transpose normal checks passed\n";
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
