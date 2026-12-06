#define LIGHT_DIAGNOSTIC
#include "gpu_readback.cpp"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <chrono>
int main(int,char**) {
    try {
        std::atomic_uint warnings{};
        {
            Window window(false); Device device; device.initialize(window,warnings);
            LightConfig light{{0,0,1},{.1f,.2f,.3f},{.6f,.4f,.2f}};
            Diagnostic reference(device); reference.init(false,false,nullptr,glm::mat4(1),false,true,light);
            Diagnostic art(device); art.init(false,false,nullptr,glm::mat4(1),false,true,light,0,glm::mat4(1),true,true);
            {
                auto folder=std::filesystem::temp_directory_path()/std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
                std::filesystem::create_directory(folder);
                try {
                    std::filesystem::copy_file(std::filesystem::path(SDL_GetBasePath())/"shaders/scene.vert.spv",folder/"scene.vert.spv");
                    bool rejected=false;
                    try { Pipeline bad(device.logical); bad.initialize(VK_FORMAT_R8G8B8A8_SRGB,device.depthFormat,art.cameraLayout,art.textures.layout(),folder,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,false,false,false,true,VK_NULL_HANDLE,true,true); }
                    catch(const std::runtime_error& e) { rejected=std::string(e.what()).find("hybrid_lit.frag.spv")!=std::string::npos; }
                    if(!rejected) throw std::runtime_error("Missing artistic shader was accepted");
                    std::filesystem::remove_all(folder);
                } catch(...) { std::filesystem::remove_all(folder); throw; }
            }
            DrawItem quad{0,{glm::mat4(1),glm::vec4(1)},0};
            auto standard=reference.draw(std::span(&quad,1));
            auto neutral=art.draw(std::span(&quad,1));
            for(size_t i=0;i<standard.size();++i) if(std::abs(int(standard[i])-int(neutral[i]))>3) throw std::runtime_error("Neutral mismatch");
            quad.material=2;
            auto texturedStandard=reference.draw(std::span(&quad,1));
            quad.art=makeArtPreset(ArtPreset::Stone,17);
            auto texturedNeutral=art.draw(std::span(&quad,1));
            for(size_t i=0;i<texturedStandard.size();++i) if(std::abs(int(texturedStandard[i])-int(texturedNeutral[i]))>3) throw std::runtime_error("Neutral texture mismatch");
            quad.material=0;
            quad.art=makeArtPreset(ArtPreset::Foliage,0); quad.art.scales.z=4;
            auto styled=art.draw(std::span(&quad,1));
            if(styled!=art.draw(std::span(&quad,1))) throw std::runtime_error("Non-deterministic art");
            size_t different=0; for(size_t i=0;i<styled.size();i+=4) if(std::abs(int(styled[i])-int(standard[i]))>=3) ++different;
            std::cout << "Neutral within 3 bytes; repeated art identical; varied pixels " << different << " / 256\n";
            if(different<16) throw std::runtime_error("Insufficient surface variation");
            {
                DrawItem extreme{11,{glm::translate(glm::mat4(1),glm::vec3(-1e6f,1e6f,0)),glm::vec4(1)},0};
                extreme.art=makeArtPreset(ArtPreset::Stone,65535);
                auto pixels=art.draw(std::span(&extreme,1));
                if(pixels[(8*16+8)*4]<30 || pixels!=art.draw(std::span(&extreme,1))) throw std::runtime_error("Large signed local coordinates unsafe");
                std::cout << "Large signed object coordinates finite and deterministic\n";
            }
            auto first=styled;
            quad.art.style.z=17;
            auto changed=art.draw(std::span(&quad,1));
            size_t changedSeed=0; for(size_t i=0;i<first.size();i+=4) if(std::abs(int(first[i])-int(changed[i]))>=2) ++changedSeed;
            std::cout << "different seed pixels " << changedSeed << "\n";
            if(changedSeed<16) throw std::runtime_error("Seed variation absent");
            std::vector<std::vector<uint8_t>> profiles;
            for(auto type:{ArtPreset::Stone,ArtPreset::Foliage,ArtPreset::Wood}) {
                quad.art=makeArtPreset(type,17); quad.art.scales.z=4;
                profiles.push_back(art.draw(std::span(&quad,1)));
            }
            for(size_t i=1;i<profiles.size();++i) {
                size_t count=0; for(size_t j=0;j<profiles[i].size();j+=4) if(std::abs(int(profiles[i][j])-int(profiles[i-1][j]))>=2) ++count;
                std::cout << "Profile " << i << " different pixels " << count << "\n";
                if(count<8) throw std::runtime_error("Profiles indistinguishable");
            }
            quad.art=makeArtPreset(ArtPreset::Foliage,0); quad.art.scales.z=4;
            quad.art.style.z=0;
            auto model=glm::rotate(glm::translate(glm::mat4(1),glm::vec3(.4f,-.2f,0)),glm::radians(90.0f),glm::vec3(0,0,1));
            Diagnostic moved(device); moved.init(false,false,nullptr,glm::inverse(model),false,true,light,0,glm::mat4(1),true,true);
            quad.object.model=model;
            auto transformed=moved.draw(std::span(&quad,1));
            int maxDiff=0; for(size_t i=0;i<first.size();++i) maxDiff=std::max(maxDiff,std::abs(int(first[i])-int(transformed[i])));
            std::cout << "Rigid object+camera transform max byte difference " << maxDiff << "\n";
            if(maxDiff>3) throw std::runtime_error("Object local marks moved");
            quad.object.model=glm::mat4(1); quad.art.scales={1,32.f,4,1};
            auto nearArt=art.draw(std::span(&quad,1));
            auto nearBase=reference.draw(std::span(&quad,1));
            glm::mat4 farCamera=glm::scale(glm::mat4(1),glm::vec3(.5f,.5f,1));
            Diagnostic farArt(device); farArt.init(false,false,nullptr,farCamera,false,true,light,0,glm::mat4(1),true,true);
            Diagnostic farBase(device); farBase.init(false,false,nullptr,farCamera,false,true,light);
            auto farPixels=farArt.draw(std::span(&quad,1)); auto farReference=farBase.draw(std::span(&quad,1));
            auto deviation=[](const auto& a,const auto& b) {
                double sum=0,square=0; int count=0;
                for(int y=5;y<11;++y) for(int x=5;x<11;++x) { auto i=(y*16+x)*4; double d=int(a[i])-int(b[i]); sum+=d; square+=d*d; ++count; }
                return std::sqrt(std::max(0.0,square/count-(sum/count)*(sum/count)));
            };
            auto nearStd=deviation(nearArt,nearBase), farStd=deviation(farPixels,farReference);
            double farMean=0;
            for(int y=5;y<11;++y) for(int x=5;x<11;++x) { auto i=(y*16+x)*4; farMean+=int(farPixels[i])-int(farReference[i]); }
            farMean/=36;
            std::cout << "Art ROI near deviation std " << nearStd << " far " << farStd << " far mean delta " << farMean << "\n";
            if(nearStd<.5 || farStd>=nearStd*.8) throw std::runtime_error("Footprint did not reduce variation");
            if(std::abs(farMean)>12) throw std::runtime_error("Far art did not approach mean colour");
            {
                glm::mat4 lp(1); lp[2][2]=-1; lp[3][2]=1;
                Diagnostic shadowStandard(device); shadowStandard.init(false,false,nullptr,glm::mat4(1),false,true,light,512,lp);
                Diagnostic shadowArt(device); shadowArt.init(false,false,nullptr,glm::mat4(1),false,true,light,512,lp,true,true);
                DrawItem receiver{0,{glm::mat4(1),glm::vec4(1)},0};
                DrawItem blocker=receiver; blocker.object.model=glm::scale(glm::translate(glm::mat4(1),glm::vec3(0,0,.2f)),glm::vec3(.2f,.2f,1));
                std::array<DrawItem,2> objects{receiver,blocker};
                auto base=shadowStandard.draw(objects); auto neutralShadow=shadowArt.draw(objects);
                for(size_t i=0;i<base.size();++i) if(std::abs(int(base[i])-int(neutralShadow[i]))>3) throw std::runtime_error("Neutral shadow mismatch");
                objects[0].art=makeArtPreset(ArtPreset::Foliage,17); objects[0].art.scales.z=4;
                auto shadowed=shadowArt.draw(objects); auto without=shadowArt.draw(std::span(objects.data(),1));
                auto at=(8*16+8)*4;
                std::cout << "Painterly shadow RGB " << int(shadowed[at]) << " " << int(shadowed[at+1]) << " " << int(shadowed[at+2]) << "; lit " << int(without[at]) << "\n";
                if(shadowed[at]<60 || shadowed[at]>=without[at]-30) throw std::runtime_error("Painterly ambient/shadow failed");
                std::ranges::reverse(objects); if(shadowArt.draw(objects)!=shadowed) throw std::runtime_error("Painterly draw order changed");
            }
            {
                auto model=glm::scale(glm::mat4(1),glm::vec3(2,.5f,3));
                Diagnostic nonuniform(device); nonuniform.init(false,false,nullptr,glm::inverse(model),false,true,light,0,glm::mat4(1),true,true);
                DrawItem item{0,{model,glm::vec4(1)},0};
                for(auto type:{ArtPreset::Stone,ArtPreset::Foliage,ArtPreset::Wood}) {
                    item.mesh=0;
                    item.art=makeArtPreset(type,5); auto pixels=nonuniform.draw(std::span(&item,1));
                    if(pixels[(8*16+8)*4]<30) throw std::runtime_error("Invalid nonuniform profile output");
                    item.mesh=10; pixels=nonuniform.draw(std::span(&item,1));
                    if(pixels[(8*16+8)*4]<30) throw std::runtime_error("Invalid degenerate-normal profile output");
                }
            }
        }
        if(warnings) throw std::runtime_error("Vulkan validation warning");
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
