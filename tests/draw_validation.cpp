#include "scene/DrawValidation.hpp"
#include "scene/MeshRegistry.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <limits>
#include <iostream>

int main() {
    try {
        for (int test=0;test<2;++test) {
            auto mesh=makeMesh(Shape::Cube);
            mesh.vertices[0].normal=test ? glm::vec3(std::numeric_limits<float>::infinity()) : glm::vec3(0);
            bool rejected=false;
            try { MeshRegistry registry; registry.add(mesh,"invalid normal"); }
            catch (const std::invalid_argument& e) { rejected=std::string(e.what()).find("normal")!=std::string::npos; }
            if(!rejected) throw std::runtime_error("Invalid normal accepted");
        }
        DrawItem item{0,{glm::mat4(1),glm::vec4(1)},0};
        for (int test=0;test<6;++test) {
            item.object.model=glm::mat4(1);
            if(test==0) item.object.model[1][1]=0;
            if(test==1) item.object.model[1]=item.object.model[0];
            if(test==2) item.object.model[1][1]=1e-8f;
            if(test==3) item.object.model[0][0]=1e30f;
            if(test==4) item.object.model[0][0]=std::numeric_limits<float>::infinity();
            if(test==5) item.object.model[0][3]=1;
            bool rejected=false;
            try { validateDrawItems(std::span(&item,1)); }
            catch(const std::invalid_argument& e) { rejected=std::string(e.what()).find("draw 0 mesh 0")!=std::string::npos; }
            if(!rejected) throw std::runtime_error("Invalid model accepted");
        }
        for(auto scale : {glm::vec3(2,.5f,3),glm::vec3(1e-4f),glm::vec3(-1,1,1)}) {
            item.object.model=glm::rotate(glm::mat4(1),.7f,glm::vec3(0,1,0));
            item.object.model=glm::scale(item.object.model,scale);
            validateDrawItems(std::span(&item,1));
        }
        std::cout << "normal and scale-aware draw validation passed\n";
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
