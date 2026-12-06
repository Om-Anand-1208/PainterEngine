#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include <glm/gtc/matrix_transform.hpp>
int main(int,char**) {
    try {
        std::atomic_uint messages{};
        {
            Window window(false); Device device; device.initialize(window,messages);
            for(uint32_t size:{512u,1024u}) {
                if(selectShadowFormat(device.physical,size)==VK_FORMAT_UNDEFINED) throw std::runtime_error("Required sampled shadow depth unsupported");
                LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
                glm::mat4 lightMatrix(1); lightMatrix[2][2]=-1; lightMatrix[3][2]=1;
                Diagnostic test(device); test.init(false,false,nullptr,glm::mat4(1),false,true,light,size,lightMatrix);
                DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};
                DrawItem blocker=receiver;
                blocker.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec3(.2f,.2f,1));
                std::array<DrawItem,2> objects{receiver,blocker};
                auto pixels=test.draw(objects);
                expect(pixels,8,8,{89,124,149,255},3);
                auto depth=test.shadowDepth(size);
                std::cout << "GPU shadow depth: blocker " << depth[0] << " receiver " << depth[1] << " expected .3 .5 tolerance .00003\n";
                if(std::abs(depth[0]-.3f)>0.00003f || std::abs(depth[1]-.5f)>0.00003f) throw std::runtime_error("Shadow depth mismatch");
                expect(pixels,2,2,{218,203,188,255},3);
                std::ranges::reverse(objects);
                if(test.draw(objects)!=pixels) throw std::runtime_error("Distinct-depth order changed shadow result");
                auto noBlocker=test.draw(std::span(&receiver,1));
                expect(noBlocker,8,8,{218,203,188,255},3);
                receiver.material=2;
                objects={receiver,blocker};
                auto textured=test.draw(objects);
                expect(textured,8,8,{40,59,72,255},3);
                blocker.object.model=glm::translate(blocker.object.model,glm::vec3(3,0,0));
                objects={receiver,blocker};
                expect(test.draw(objects),8,8,{109,102,93,255},3);
                std::cout << "Shadow production readback passed at " << size << "\n";
            }
            {
                LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
                glm::mat4 outside(1); outside[3][0]=3;
                Diagnostic test(device); test.init(false,false,nullptr,glm::mat4(1),false,true,light,512,outside);
                DrawItem white{0,{glm::mat4(1),glm::vec4(1)},0};
                expect(test.draw(std::span(&white,1)),8,8,{218,203,188,255},3);
            }
            {
                LightConfig light{{1,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
                glm::mat4 slanted(1); slanted[2][2]=-1; slanted[3][2]=1; slanted[2][0]=2; slanted[3][0]=-1;
                Diagnostic test(device); test.init(false,false,nullptr,glm::mat4(1),false,true,light,512,slanted);
                DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};
                DrawItem blocker=receiver;
                blocker.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec3(.2f,.2f,1));
                std::array<DrawItem,2> objects{receiver,blocker};
                auto pixels=test.draw(objects);
                expect(pixels,8,8,{192,185,177,255},3);
                expect(pixels,11,8,{89,124,149,255},3);
            }
            {
                LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
                glm::mat4 lightMatrix(1); lightMatrix[2][2]=-1; lightMatrix[3][2]=1;
                glm::mat4 movedCamera(1); movedCamera[3][0]=.25f;
                Diagnostic test(device); test.init(false,false,nullptr,movedCamera,false,true,light,512,lightMatrix);
                DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};
                DrawItem blocker=receiver;
                blocker.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec3(.2f,.2f,1));
                std::array<DrawItem,2> objects{receiver,blocker};
                auto pixels=test.draw(objects);
                expect(pixels,10,8,{89,124,149,255},3);
                expect(pixels,4,4,{218,203,188,255},3);
            }
        }
        if(messages) throw std::runtime_error("Vulkan validation warning or error");
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
