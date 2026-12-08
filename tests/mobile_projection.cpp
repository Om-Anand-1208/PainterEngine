#include "platform/mobile/explore.hpp"
#include "scene/Camera.hpp"
#include <glm/gtc/matrix_inverse.hpp>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace painter::explore;
static void require(bool value,const char* message) { if (!value) throw std::runtime_error(message); }
int main() {
    Camera camera;
    const auto original=Camera::projection(1600.f/720.f);
    const auto expected=camera.projectionForView(1600.f/720.f);
    for(int c=0;c<4;++c) for(int r=0;r<4;++r) require(original[c][r]==expected[c][r],"default projection changed");
    for (float zoom : {1.f,1.5f,2.f,3.f}) {
        camera.setVerticalFov(fovForZoom(zoom));
        const auto projected=camera.projectionForView(1600.f/720.f);
        require(std::abs(projected[0][0]/original[0][0]-zoom)<.0001f,"horizontal magnification");
        require(std::abs(projected[1][1]/original[1][1]-zoom)<.0001f,"vertical magnification");
        auto ray=glm::inverse(projected)*glm::vec4(.4f,-.2f,1.f,1.f);
        auto world=projected*ray; world/=world.w;
        require(std::abs(world.x-.4f)<.0001f && std::abs(world.y+.2f)<.0001f,"inverse projection alignment");
    }
    bool rejected=false;try { camera.setVerticalFov(0); } catch(const std::invalid_argument&) { rejected=true; }
    require(rejected,"invalid FOV not rejected");
    std::cout << "PASS production projection magnification and inverse alignment\n";
}
