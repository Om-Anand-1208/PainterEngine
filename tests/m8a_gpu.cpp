#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

static void camera(Diagnostic& d, m8a::Config config, glm::vec3 eye, glm::mat4 inverse, LightConfig light) {
    auto frame=makeFrameUniform(glm::mat4(1),light);
    frame.lightViewProjection=d.lightMatrix;
    std::array<float,16> matrix{};
    std::copy_n(glm::value_ptr(inverse),16,matrix.begin());
    frame.environment=m8a::makeTail(config,{eye.x,eye.y,eye.z},matrix);
    d.uniform.write(std::as_bytes(std::span(&frame,1)));
}
static int encode(float x) {
    x=std::clamp(x,0.f,1.f);
    return int(std::lround(255.f*(x<=.0031308f ? 12.92f*x : 1.055f*std::pow(x,1.f/2.4f)-.055f)));
}
int main() {
    try {
        std::atomic_uint messages{};
        {
            Window window(false); Device device; device.initialize(window,messages);
            LightConfig light{{0,0,1},{.1f,.2f,.3f},{0,0,0}};
            Diagnostic baseline(device), sky(device);
            baseline.init(false,false,nullptr,glm::mat4(1),false,true,light);
            sky.init(false,false,nullptr,glm::mat4(1),false,true,light,0,glm::mat4(1),false,false,nullptr,false,true);
            DrawItem white{0,{glm::mat4(1),glm::vec4(1)},0};
            auto original=baseline.draw(std::span(&white,1));
            m8a::Config c; c.enabled=true; c.density=0;
            camera(sky,c,{0,0,-10},glm::translate(glm::mat4(1),glm::vec3(0,0,-10)),light);
            auto zero=sky.draw(std::span(&white,1));
            if (zero!=original) throw std::runtime_error("zero-density geometry differs");
            c.density=.1f; camera(sky,c,{0,0,-10},glm::mat4(1),light);
            auto fogged=sky.draw(std::span(&white,1));
            auto expected=m8a::fog(c,{.1f,.2f,.3f},{.0625f,.0625f,.5f},{0,0,-10});
            expect(fogged,8,8,{encode(expected[0]),encode(expected[1]),encode(expected[2]),255},3);
            camera(sky,c,{0,0,-20},glm::mat4(1),light);
            auto farFogged=sky.draw(std::span(&white,1));
            auto farExpected=m8a::fog(c,{.1f,.2f,.3f},{.0625f,.0625f,.5f},{0,0,-20});
            expect(farFogged,8,8,{encode(farExpected[0]),encode(farExpected[1]),encode(farExpected[2]),255},3);
            c.density=0;
            camera(sky,c,{0,0,0},glm::mat4(1),light);
            auto a=sky.draw({});
            glm::vec3 offset{3,5,-7};
            camera(sky,c,offset,glm::translate(glm::mat4(1),offset),light);
            auto b=sky.draw({});
            for(size_t i=0;i<a.size();++i) if(std::abs(int(a[i])-int(b[i]))>1) throw std::runtime_error("sky changed under translation");
            camera(sky,c,{0,0,0},glm::rotate(glm::mat4(1),glm::radians(60.f),glm::vec3(0,1,0)),light);
            if(sky.draw({})==a) throw std::runtime_error("sky did not change under rotation");
            auto fixture=loadGlb(PAINTER_MASK_FIXTURE);
            Diagnostic cutout(device);
            cutout.init(false,false,nullptr,glm::mat4(1),false,true,light,0,glm::mat4(1),false,false,&fixture,false,true);
            camera(cutout,c,{0,0,0},glm::mat4(1),light);
            auto emptySky=cutout.draw({});
            DrawItem masked{0,{glm::mat4(1),glm::vec4(1)},cutout.maskMaterial};
            auto holes=cutout.draw(std::span(&masked,1));
            auto pixel=[](const std::vector<uint8_t>& v,int x,int y,int channel) { return v[(y*16+x)*4+channel]; };
            for(int ch=0;ch<4;++ch) if(pixel(holes,2,2,ch)!=pixel(emptySky,2,2,ch)) throw std::runtime_error("cutout hole did not reveal sky");
            if(pixel(holes,10,2,0)==pixel(emptySky,10,2,0) && pixel(holes,10,2,1)==pixel(emptySky,10,2,1)) throw std::runtime_error("cutout opaque region did not draw");
            for (bool hybrid : {false,true}) {
                Diagnostic plainArt(device), skyArt(device);
                plainArt.init(false,false,nullptr,glm::mat4(1),false,true,light,0,glm::mat4(1),true,hybrid);
                skyArt.init(false,false,nullptr,glm::mat4(1),false,true,light,0,glm::mat4(1),true,hybrid,nullptr,false,true);
                camera(skyArt,c,{0,0,0},glm::mat4(1),light);
                if(plainArt.draw(std::span(&white,1))!=skyArt.draw(std::span(&white,1))) throw std::runtime_error("zero-density artistic geometry differs");
            }
            {
                glm::mat4 matrix(1); matrix[2][2]=-1; matrix[3][2]=1;
                Diagnostic shadow(device);
                shadow.init(false,false,nullptr,glm::mat4(1),false,true,light,512,matrix,false,false,nullptr,false,true);
                auto blocker=white;
                blocker.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec3(.2f,.2f,1));
                std::array<DrawItem,2> pair{white,blocker};
                camera(shadow,c,{0,0,-10},glm::mat4(1),light); shadow.draw(pair); auto noFog=shadow.shadowDepth(512);
                c.density=.1f; camera(shadow,c,{0,0,-10},glm::mat4(1),light); shadow.draw(pair); auto withFog=shadow.shadowDepth(512);
                if(noFog!=withFog) throw std::runtime_error("fog changed shadow map depths");
            }
            std::cout << "PASS: GPU zero-density geometry identity, near/far numerical fog and sky camera invariance\n";
        }
        if(messages) throw std::runtime_error("Vulkan validation message");
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
