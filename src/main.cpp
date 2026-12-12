#include "platform/Window.hpp"
#include "scene/Glb.hpp"
#include "scene/WaterValidation.hpp"
#include "render/Renderer.hpp"
#include "render/quality/quality.hpp"
#include "render/quality/menu_adapter.hpp"
#ifdef __ANDROID__
#include "platform/mobile/vulkan_capabilities.hpp"
#include "platform/mobile/android_log.hpp"
#include "platform/mobile/recovery.hpp"
#include "platform/mobile/walk_ground.hpp"
#include "platform/mobile/r5_art_obstacles.hpp"
#include "platform/mobile/r5_authored_obstacles.hpp"
#include "platform/mobile/lake_swim.hpp"
#include "platform/mobile/lake_swim_r4.hpp"
#include "platform/mobile/water_interaction.hpp"
#endif
#include <SDL3/SDL_main.h>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <chrono>
#include <charconv>
#include <iostream>
#include <limits>
#include <optional>
#include <cstdlib>
#include <cerrno>
#include <string_view>
#include <fstream>
#ifdef __ANDROID__
#include <cerrno>
#include <cstdlib>
#endif

namespace {
struct Options {
    uint64_t frames{};
    bool reverseDrawOrder{};
    std::filesystem::path asset;
    std::filesystem::path skyPanorama;
    std::filesystem::path waterTexture;
#ifdef __ANDROID__
    std::filesystem::path shaderDir;
    bool explore{};
#endif
    bool lighting{};
    bool lightingScene{};
    bool shadows{};
    bool benchmark{};
    bool coverageMips{};
    bool painterly{};
    bool hybrid{};
    bool animeTone{};
    bool softShadow{};
    bool artScene{};
    bool artSweep{};
    bool artViewSpecified{};
    int artOverride{-1};
    std::string_view artView{"mid"};
    std::string_view courtyardView{};
    std::string_view foliageView{};
    uint32_t shadowSize{1024};
    m8a::Config environment{};
    bool fogSpecified{};
    bool localShadowFit{};
    bool animeDaylight{},clouds{},water{};
    float lakeWindStrength{.45f};
    std::optional<float> fixedPhase;
    std::optional<painter::quality::Tier> quality;
    std::optional<unsigned> scaleOverride, capOverride;
    unsigned renderScale{100}, fpsCap{};
    bool shadowSpecified{},forceComposite{},showOverlay{true};
};

bool isR4JungleScene(const std::filesystem::path& path) { return path.filename()=="jungle-lake-r4.glb" || path.filename()=="jungle-lake-r5.glb" || path.filename()=="jungle-lake-r5-art.glb" || path.filename()=="jungle-lake-r5-authored.glb"; }
bool isJungleScene(const std::filesystem::path& path) { return path.filename()=="jungle-lake.glb" || isR4JungleScene(path); }
bool hasWaterScene(const std::filesystem::path& path) {
    return path.filename()=="pool-courtyard.glb" || path.filename()=="hero-corner.glb" || path.filename()=="m8cr3-corner.glb" || isJungleScene(path);
}

void applyQuality(Options& options,painter::quality::Tier tier) {
    if(options.painterly||options.hybrid)throw std::runtime_error("Quality presets require standard art mode");
    auto preset=painter::quality::get(tier);options.quality=tier;options.renderScale=preset.scalePercent;
    if(!options.shadowSpecified)options.shadowSize=preset.shadowSize;
    options.clouds=options.environment.enabled && preset.clouds;
    options.water=options.environment.enabled && preset.water && hasWaterScene(options.asset);
    options.fpsCap=30;
}

Options parse(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        std::string_view flag(argv[i]);
#ifdef __ANDROID__
        if (flag == "--explore") { options.explore=true; continue; }
        if (flag == "--shader-dir" && i + 1 < argc) {
            options.shaderDir = argv[++i];
            if (options.shaderDir.empty()) throw std::runtime_error("Empty shader directory");
            continue;
        }
#endif
        if (flag == "--quality" && i+1<argc) { options.quality=painter::quality::parse(argv[++i]); continue; }
        if ((flag=="--render-scale" || flag=="--fps-cap") && i+1<argc) {
            std::string_view value(argv[++i]);unsigned n{};
            auto [end,error]=std::from_chars(value.data(),value.data()+value.size(),n);
            if(error!=std::errc{}||end!=value.data()+value.size())throw std::runtime_error("Invalid quality number");
            if(flag=="--render-scale"){if(n<50||n>100)throw std::runtime_error("Render scale must be 50..100");options.scaleOverride=n;}
            else {if(n!=30&&n!=60)throw std::runtime_error("FPS cap must be 30 or 60");options.capOverride=n;}
            continue;
        }
        if(flag=="--force-composite"){options.forceComposite=true;continue;}
        if (flag == "--shadow-fit" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            if (value == "local") options.localShadowFit = true;
            else if (value == "full") options.localShadowFit = false;
            else throw std::runtime_error("Shadow fit must be full or local");
            continue;
        }
        if (flag == "--daylight-style" && i + 1 < argc) {
            std::string_view v(argv[++i]); if(v!="classic" && v!="anime") throw std::runtime_error("Invalid daylight style"); options.animeDaylight=v=="anime";continue;
        }
        if ((flag == "--clouds" || flag == "--water") && i + 1 < argc) {
            std::string_view v(argv[++i]);if(v!="on"&&v!="off")throw std::runtime_error("Expected on or off");
            (flag=="--clouds"?options.clouds:options.water)=v=="on";continue;
        }
        if (flag == "--effect-phase" && i+1<argc) {
            char* end=nullptr;errno=0;const char* begin=argv[++i];float phase=std::strtof(begin,&end);
            if(errno||end==begin||*end||!std::isfinite(phase)||phase<0||phase>m8b::tau)throw std::runtime_error("Invalid effect phase");options.fixedPhase=phase;continue;
        }
        if (flag == "--lake-wind" && i+1<argc) {
            std::string_view wind(argv[++i]);
            if(wind=="calm")options.lakeWindStrength=0.f;
            else if(wind=="breeze")options.lakeWindStrength=.45f;
            else if(wind=="windy")options.lakeWindStrength=.9f;
            else throw std::runtime_error("Lake wind must be calm, breeze or windy");
            continue;
        }
        if (flag == "--water-texture" && i + 1 < argc) { options.waterTexture=argv[++i]; if(options.waterTexture.empty()) throw std::runtime_error("Empty water texture path"); continue; }
        if (flag == "--sky-panorama" && i + 1 < argc) { options.skyPanorama=argv[++i]; if(options.skyPanorama.empty()) throw std::runtime_error("Empty panorama path"); continue; }
        if (flag == "--environment" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            if (value == "daylight") options.environment.enabled = true;
            else if (value == "off") options.environment.enabled = false;
            else throw std::runtime_error("Environment must be off or daylight");
            continue;
        }
        if (flag == "--fog-density" && i + 1 < argc) {
            std::string_view value(argv[++i]);
#ifdef __ANDROID__
            char* end=nullptr;
            errno=0;
            options.environment.density=std::strtof(argv[i],&end);
            if (errno==ERANGE || end==argv[i] || end!=argv[i]+value.size()) throw std::runtime_error("Invalid fog density");
#else
            auto [end, error] = std::from_chars(value.data(), value.data()+value.size(), options.environment.density);
            if (error != std::errc{} || end != value.data()+value.size()) throw std::runtime_error("Invalid fog density");
#endif
            options.fogSpecified = true;
            continue;
        }
        if (flag == "--foliage-mips" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            if (value == "coverage") options.coverageMips = true;
            else if (value == "ordinary") options.coverageMips = false;
            else throw std::runtime_error("Foliage mips must be ordinary or coverage");
            continue;
        }
        if (flag == "--benchmark") { options.benchmark = true; continue; }
        if (flag == "--reverse-draw-order") {
            options.reverseDrawOrder = true;
            continue;
        }
        if (flag == "--asset" && i + 1 < argc) {
            options.asset = argv[++i];
            if (options.asset.empty()) throw std::runtime_error("Asset path is empty");
            continue;
        }
        if (flag == "--foliage-view" && i + 1 < argc) {
            options.foliageView=argv[++i];
            if(options.foliageView!="close" && options.foliageView!="mid" && options.foliageView!="far" && options.foliageView!="grazing" && options.foliageView!="front" && options.foliageView!="side" && options.foliageView!="back") throw std::runtime_error("Unknown foliage view");
            continue;
        }
        if (flag == "--courtyard-view" && i + 1 < argc) {
            options.courtyardView=argv[++i];
            if(options.courtyardView!="overview" && options.courtyardView!="close" && options.courtyardView!="grazing" && options.courtyardView!="eye" && options.courtyardView!="underwater") throw std::runtime_error("Unknown courtyard view");
            continue;
        }
        if (flag == "--art" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            options.animeTone=false;
            if (value == "standard") { options.painterly=false; options.hybrid=false; }
            else if (value == "anime") { options.painterly=false; options.hybrid=false; options.animeTone=true; }
            else if (value == "painterly") { options.painterly=true; options.hybrid=false; }
            else if (value == "hybrid") { options.painterly=true; options.hybrid=true; }
            else throw std::runtime_error("Unknown art mode");
            continue;
        }
        if (flag == "--shadow-filter" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            if (value == "hard") options.softShadow=false;
            else if (value == "pcf4") options.softShadow=true;
            else throw std::runtime_error("Shadow filter must be hard or pcf4");
            continue;
        }
        if (flag == "--art-sweep") { options.artSweep=true; continue; }
        if (flag == "--art-view" && i + 1 < argc) {
            options.artViewSpecified=true;
            options.artView=argv[++i];
            if(options.artView!="close" && options.artView!="mid" && options.artView!="far" && options.artView!="grazing") throw std::runtime_error("Unknown art view");
            continue;
        }
        if (flag == "--art-profile" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            if(value=="neutral") options.artOverride=0;
            else if(value=="stone") options.artOverride=1;
            else if(value=="foliage") options.artOverride=2;
            else if(value=="wood") options.artOverride=3;
            else throw std::runtime_error("Unknown art profile");
            continue;
        }
        if (flag == "--lighting" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            if (value == "legacy") { options.lighting = false; options.shadows = false; }
            else if (value == "lit") { options.lighting = true; options.shadows = false; }
            else if (value == "shadow") { options.lighting = true; options.shadows = true; }
            else throw std::runtime_error("Unknown lighting mode");
            continue;
        }
        if (flag == "--shadow-size" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            auto [end,error]=std::from_chars(value.data(),value.data()+value.size(),options.shadowSize);
            if (error != std::errc{} || end != value.data()+value.size() || (options.shadowSize!=512 && options.shadowSize!=1024 && options.shadowSize!=2048)) throw std::runtime_error("Shadow size must be 512, 1024 or 2048");
            options.shadowSpecified=true;
            continue;
        }
        if (flag == "--scene" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            if (value=="art") { options.artScene=true; options.lightingScene=true; }
            else if (value=="lighting") { options.artScene=false; options.lightingScene=true; }
            else throw std::runtime_error("Unknown scene");
            continue;
        }
        if (flag == "--help") {
            std::cout << "Usage: painter_engine [--frames positive-integer] [--reverse-draw-order] [--asset PATH] [--courtyard-view overview|close|grazing|eye] [--foliage-view close|mid|far|grazing|front|side|back] [--foliage-mips ordinary|coverage] [--scene lighting|art] [--lighting legacy|lit|shadow] [--quality low|medium|high|ultra] [--render-scale 50..100] [--fps-cap 30|60] [--environment off|daylight] [--daylight-style classic|anime] [--clouds on|off] [--water on|off] [--effect-phase 0..2pi] [--fog-density 0..1] [--shadow-fit full|local] [--shadow-size 512|1024|2048] [--art standard|painterly|hybrid] [--art-profile neutral|stone|foliage|wood] [--art-view close|mid|far|grazing] [--art-sweep]\n";
            std::exit(0);
        }
        if (flag == "--frames" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), options.frames);
            if (error == std::errc{} && end == value.data() + value.size() && options.frames) continue;
        }
        throw std::runtime_error("Usage: painter_engine [--frames positive-integer] [--reverse-draw-order] [--asset PATH] [--courtyard-view overview|close|grazing|eye] [--foliage-view close|mid|far|grazing|front|side|back] [--foliage-mips ordinary|coverage] [--scene lighting|art] [--lighting legacy|lit|shadow] [--quality low|medium|high|ultra] [--render-scale 50..100] [--fps-cap 30|60] [--environment off|daylight] [--daylight-style classic|anime] [--clouds on|off] [--water on|off] [--effect-phase 0..2pi] [--fog-density 0..1] [--shadow-fit full|local] [--shadow-size 512|1024|2048] [--art standard|painterly|hybrid] [--art-profile neutral|stone|foliage|wood] [--art-view close|mid|far|grazing] [--art-sweep]");
    }
    if(options.quality)applyQuality(options,*options.quality);
    if(options.scaleOverride)options.renderScale=*options.scaleOverride;
    if(options.capOverride)options.fpsCap=*options.capOverride;
    if (!options.foliageView.empty() && (options.asset.empty() || !options.courtyardView.empty())) throw std::runtime_error("Foliage view requires --asset and no courtyard view");
    if (!options.courtyardView.empty() && options.asset.empty()) throw std::runtime_error("Courtyard view requires --asset");
    if (options.courtyardView=="underwater" && !isJungleScene(options.asset)) throw std::runtime_error("Underwater view requires the jungle lake scene");
    if ((options.artViewSpecified || options.artSweep) && !options.artScene) throw std::runtime_error("Art view and sweep require --scene art");
    if (options.artSweep && !options.frames) throw std::runtime_error("Art sweep requires --frames");
    if (options.artOverride>=0 && (!options.painterly || options.asset.empty())) throw std::runtime_error("--art-profile requires --art painterly and --asset");
    if (options.painterly && !options.lighting) throw std::runtime_error("Painterly art requires lit or shadow lighting");
    if (options.animeTone && !options.lighting) throw std::runtime_error("Anime tone requires lit or shadow lighting");
    if (options.softShadow && (!options.shadows || options.painterly || options.hybrid)) throw std::runtime_error("PCF4 requires standard or anime shadow lighting");
    if (options.lightingScene && !options.asset.empty()) throw std::runtime_error("--scene conflicts with --asset");
    if ((options.animeDaylight||options.clouds||options.water)&&!options.environment.enabled) throw std::runtime_error("M8B requires daylight environment");
    if (options.water&&(options.painterly||options.hybrid||options.asset.empty())) throw std::runtime_error("M8B water requires standard lit/shadow and an asset");
    if(options.animeDaylight){options.environment.horizon=m8b::horizon;options.environment.zenith=m8b::zenith;if(!options.fogSpecified)options.environment.density=.012f;}
    m8a::validated(options.environment);
    if (options.environment.enabled && !options.lighting) throw std::runtime_error("Environment requires lit or shadow lighting");
    if (options.fogSpecified && !options.environment.enabled) throw std::runtime_error("Fog density requires daylight environment");
    if (options.localShadowFit && (!options.shadows || options.asset.filename() != "valley-courtyard.glb")) throw std::runtime_error("Local fit requires shadows and the M8A valley courtyard");
    return options;
}

void run(Options options, std::atomic_uint& validationErrors) {
#ifdef __ANDROID__
    const auto qualityFile=options.shaderDir.parent_path()/"quality.cfg";
    if(options.explore && !options.quality && !options.scaleOverride && !options.capOverride && !options.painterly) {
        std::ifstream f(qualityFile);std::string version,name;unsigned cap{},overlay{};
        if(f>>version>>name>>cap>>overlay) {
            try { if(version!="m8q1" || (cap!=30 && cap!=60) || overlay>1)throw std::invalid_argument("invalid saved quality");
                applyQuality(options,painter::quality::parse(name));options.fpsCap=cap;options.showOverlay=overlay;
            } catch(const std::exception&) { __android_log_write(ANDROID_LOG_WARN,"PainterEngine","Ignoring invalid saved quality settings"); }
        }
    }
#endif
    const auto limit = options.frames;
    Camera camera;
    MeshRegistry registry;
    Materials materials;
    std::vector<DrawItem> scene;
    if (options.asset.empty()) {
        for (auto shape : {Shape::Plane, Shape::Cube, Shape::Sphere})
            registry.add(makeMesh(shape), "built-in");
        scene = makeScene();
        if (options.lightingScene) {
            auto model = glm::translate(glm::mat4(1), glm::vec3(-1.5f, 0.8f, 2.8f));
            model = glm::scale(model, glm::vec3(0.7f, 1.6f, 0.7f));
            scene.push_back({static_cast<uint32_t>(Shape::Cube), {model, glm::vec4(0.75f,0.68f,0.48f,1)}});
            auto receiver = glm::translate(glm::mat4(1), glm::vec3(-1.5f, 0.15f, 2.8f));
            receiver = glm::scale(receiver, glm::vec3(2.5f, 0.3f, 2.5f));
            scene.push_back({static_cast<uint32_t>(Shape::Cube), {receiver, glm::vec4(0.5f,0.55f,0.65f,1)}});
            if(options.artScene) {
                auto wood=glm::scale(glm::translate(glm::mat4(1),glm::vec3(3.5f,1.0f,2.6f)),glm::vec3(.55f,2.0f,.55f));
                auto leaves=glm::scale(glm::translate(glm::mat4(1),glm::vec3(3.5f,2.65f,2.6f)),glm::vec3(1.35f));
                scene.push_back({static_cast<uint32_t>(Shape::Cube),{wood,glm::vec4(.55f,.32f,.14f,1)}});
                scene.push_back({static_cast<uint32_t>(Shape::Sphere),{leaves,glm::vec4(.18f,.48f,.21f,1)}});
            }
        }
    } else {
        auto imported = loadGlb(options.asset);
        registry = std::move(imported.meshes);
        materials = std::move(imported.materials);
        glm::vec3 minimum(std::numeric_limits<float>::max());
        glm::vec3 maximum(std::numeric_limits<float>::lowest());
        for (const auto& item : imported.items) {
            scene.push_back({item.mesh, item.object, item.material});
            const auto& mesh = registry.at(item.mesh);
            for (int corner = 0; corner < 8; ++corner) {
                glm::vec3 p(corner & 1 ? mesh.maximum.x : mesh.minimum.x,
                            corner & 2 ? mesh.maximum.y : mesh.minimum.y,
                            corner & 4 ? mesh.maximum.z : mesh.minimum.z);
                auto world = glm::vec3(item.object.model * glm::vec4(p, 1));
                minimum = glm::min(minimum, world);
                maximum = glm::max(maximum, world);
            }
        }
        // The authored R5 backdrop extends beyond the generic fit guard. Its
        // eye view is supplied explicitly below and uses the existing far plane.
        if (!((options.asset.filename()=="jungle-lake-r5-art.glb" || options.asset.filename()=="jungle-lake-r5-authored.glb") && options.courtyardView=="eye"))
            camera.fit(minimum, maximum);
        if(options.asset.filename()=="pool-courtyard.glb") camera.setView({.2f,2.7f,7.9f},{0.f,.85f,-3.2f});
        if(options.foliageView=="close") camera.setView({3.2f,3.5f,5.f},{0.f,3.2f,0.f});
        else if(options.foliageView=="mid") camera.setView({6.f,5.f,9.f},{0.f,3.f,0.f});
        else if(options.foliageView=="far") camera.setView({13.f,7.f,20.f},{0.f,3.f,0.f});
        else if(options.foliageView=="grazing") camera.setView({6.f,1.4f,7.f},{0.f,3.f,0.f});
        else if(options.foliageView=="front") camera.setView({0.f,4.2f,11.f},{0.f,3.6f,0.f});
        else if(options.foliageView=="side") camera.setView({11.f,4.2f,0.f},{0.f,3.6f,0.f});
        else if(options.foliageView=="back") camera.setView({0.f,4.2f,-11.f},{0.f,3.6f,0.f});
        if(options.courtyardView=="overview") camera.setView({11.f,11.f,18.f},{0.f,1.f,-1.f});
        else if(options.courtyardView=="close") camera.setView({0.f,2.5f,2.f},{0.f,1.8f,-6.75f});
        else if(options.courtyardView=="grazing") camera.setView({6.f,1.3f,5.f},{0.f,1.5f,-6.f});
        else if(options.courtyardView=="eye") camera.setView({0.f,1.7f,4.5f},{0.f,1.8f,-4.5f});
        if(isJungleScene(options.asset) && options.courtyardView=="eye") camera.setView({0.f,1.7f,12.f},{0.f,1.4f,-2.f});
        if(isJungleScene(options.asset) && options.courtyardView=="underwater") camera.setView({0.f,-1.1f,1.f},{0.f,-.45f,-5.f});
    }
    if (!options.skyPanorama.empty()) {
        if (!options.environment.enabled) throw std::runtime_error("Panorama requires daylight environment");
        std::ifstream file(options.skyPanorama, std::ios::binary | std::ios::ate);
        const auto length=file.tellg();
        if(length<=0 || length>32*1024*1024) throw std::runtime_error("Invalid panorama file size");
        std::vector<uint8_t> bytes(static_cast<size_t>(length)); file.seekg(0);
        if(!file.read(reinterpret_cast<char*>(bytes.data()),length)) throw std::runtime_error("Cannot read panorama");
        auto image=decodePng(bytes);
        if(image.width!=2*image.height || image.width>2048) throw std::runtime_error("Panorama must be 2:1 and at most 2048 pixels wide");
        auto imageId=materials.addImage(std::move(image)); SamplerData sampler; sampler.wrapT=33071;
        auto textureId=materials.addTexture({imageId,sampler}); MaterialData mat; mat.texture=textureId;
        options.environment.panoramaMaterial=materials.addMaterial(mat);
    }
    if(options.artScene) {
        glm::vec3 position{5.2f,4.f,9.f};
        if(options.artView=="close") position={3.f,2.4f,5.3f};
        else if(options.artView=="far") position={10.4f,6.5f,18.f};
        else if(options.artView=="grazing") position={8.f,1.2f,9.f};
        camera.setView(position,{0,1,0});
    }
    if (options.painterly) for(size_t i=0;i<scene.size();++i) {
        auto preset=ArtPreset::Stone;
        if(options.artOverride>=0) preset=static_cast<ArtPreset>(options.artOverride);
        else if(options.artScene && (i==4 || i==8)) preset=ArtPreset::Foliage;
        else if(options.artScene && (i==2 || i==7)) preset=ArtPreset::Wood;
        scene[i].art=makeArtPreset(preset,uint32_t((i*73u)&65535u));
    }
    std::cout << "Scene: " << scene.size() << " instances\n";
    LightConfig sceneLight{};
    if(options.animeDaylight){sceneLight.ambient={m8b::ambient[0],m8b::ambient[1],m8b::ambient[2]};sceneLight.direct={m8b::direct[0],m8b::direct[1],m8b::direct[2]};}
    m8b::Effects effects{options.fixedPhase.value_or(0.f),options.clouds?1.f:0.f,options.water?1.f:0.f,isR4JungleScene(options.asset)?(options.courtyardView=="underwater"?4.f:3.f):(isJungleScene(options.asset)?(options.courtyardView=="underwater"?2.f:1.f):0.f)};
    std::array<glm::vec4,4> lakeRipples{};
    float windPhase=options.fixedPhase.value_or(0.f);
    if(isJungleScene(options.asset)) for(auto& item:scene) if(registry.at(item.mesh).name=="m8b_water_surface") item.lakeWater=true;
    if(options.water){
        unsigned count=0;
        for(auto& item:scene)if(registry.at(item.mesh).name=="m8b_water_surface"){
            const auto& mat=materials.material(item.material);
            validateWaterSurface(registry.at(item.mesh),item,mat);
            item.water=true;item.lakeWater=isJungleScene(options.asset);++count;
        }
        if(count!=1)throw std::runtime_error("Expected exactly one authored water surface");
    }
    if(!options.waterTexture.empty()) {
        if(!isR4JungleScene(options.asset)) throw std::invalid_argument("Water texture override requires the R4 lake");
        std::ifstream file(options.waterTexture,std::ios::binary|std::ios::ate);
        auto size=file.tellg();if(size<=0 || size>16*1024*1024)throw std::invalid_argument("Invalid water PNG size");
        std::vector<uint8_t> bytes(static_cast<size_t>(size));
        if(!file.seekg(0).read(reinterpret_cast<char*>(bytes.data()),size))throw std::runtime_error("Water PNG read failed");
        auto image=decodePng(bytes);
        if(image.width!=image.height || image.width>2048)throw std::invalid_argument("Water texture must be square and at most 2048 pixels");
        auto imageId=materials.addImage(std::move(image));auto texture=materials.addTexture({imageId,{}});
        MaterialData data{};data.texture=texture;auto material=materials.addMaterial(data);unsigned count=0;
        for(auto& item:scene)if(registry.at(item.mesh).name=="m8b_water_surface") {item.material=material;item.paintedWater=true;++count;}
        if(count!=1)throw std::runtime_error("Expected one water surface for texture override");
        std::cout << "R4 painted water texture loaded\n";
    }
    std::vector<DrawItem> shadowFitItems;
    if (options.localShadowFit) {
        size_t terrainCount=0;
        for (const auto& item : scene) {
            if (registry.at(item.mesh).name == "terrain") ++terrainCount;
            else shadowFitItems.push_back(item);
        }
        if (terrainCount != 1 || shadowFitItems.empty()) throw std::runtime_error("Expected exactly one M8A terrain mesh for local fit");
        std::cout << "Local shadow fit: " << shadowFitItems.size() << " static items, terrain excluded from bounds only\n";
    }
#ifdef __ANDROID__
    using namespace painter::explore;
    std::vector<Triangle> walkable;
    std::vector<Box> obstacles;
    const float spawnZ=isJungleScene(options.asset)?12.f:4.5f;
    Player player({0,0,spawnZ});
    LakeSwim lakeSwim;
    painter::lake_r4::State lakeR4;
    painter::water::Interaction lakeInteraction;
    auto explorationPose=[&](){ auto p=player.pose(); if(isR4JungleScene(options.asset) && lakeR4.initialized) { float offset=lakeR4.eye-p.eye.y;p.eye.y+=offset;p.target.y+=offset; } else if(lakeSwim.swimming()) { float offset=lakeSwim.eyeY()-p.eye.y;p.eye.y+=offset;p.target.y+=offset; } return p; };
    Hud hud(2.222222f);
    if (options.explore) {
        const bool poolScene=options.asset.filename()=="pool-courtyard.glb";
        const bool heroScene=options.asset.filename()=="hero-corner.glb" || options.asset.filename()=="m8cr3-corner.glb";
        const bool jungleScene=isJungleScene(options.asset);
        if (!poolScene && !heroScene && !jungleScene && options.asset.filename() != "valley-courtyard.glb") throw std::runtime_error("Exploration requires an authored walkable scene");
        for (const auto& item : scene) {
            const auto& mesh=registry.at(item.mesh);
            if (mesh.name.rfind("terrain",0)!=0 && mesh.name != "path" && mesh.name.rfind("floor",0)!=0) continue;
            for (size_t i=0; i+2<mesh.data.indices.size(); i+=3) {
                auto point=[&](uint32_t index) { auto v=glm::vec3(item.object.model * glm::vec4(mesh.data.vertices.at(index).position,1)); return V3{v.x,v.y,v.z}; };
                walkable.push_back({point(mesh.data.indices[i]),point(mesh.data.indices[i+1]),point(mesh.data.indices[i+2])});
            }
        }
        auto floor=floorAt(player.feet(),walkable,0.f,2.f,2.f);
        if (!floor) throw std::runtime_error("No designated walkable floor at exploration spawn");
        player=Player({0,*floor,spawnZ});
        obstacles={{{-5.83f,0,-4.75f},{-1.87f,2.3f,-4.15f}},{{1.87f,0,-4.75f},{5.83f,2.3f,-4.15f}},
                   {{-3.13f,0,-2.28f},{-2.37f,2.8f,-1.52f}},{{2.37f,0,-2.28f},{3.13f,2.8f,-1.52f}},
                   {{-2.9f,0,-.85f},{-2.2f,2.f,-.15f}},{{2.7f,0,-2.6f},{3.3f,2.f,-2.f}}};
        if(poolScene) obstacles={{{-6,0,-6},{6,.38f,-5.7f}},{{-6,0,-5.7f},{-5.7f,.38f,6}},{{5.7f,0,-5.7f},{6,.38f,6}},
            {{-5.36f,0,-5.16f},{-4.64f,2.8f,-4.44f}},{{-2.86f,0,-5.16f},{-2.14f,2.8f,-4.44f}},{{2.14f,0,-5.16f},{2.86f,2.8f,-4.44f}},{{4.64f,0,-5.16f},{5.36f,2.8f,-4.44f}},{{-1.73f,0,-5.12f},{-1.27f,2,-4.48f}},{{1.27f,0,-5.12f},{1.73f,2,-4.48f}},
            {{-3.3f,-1,-2.3f},{3.3f,3,2.3f}}}; // no swimming in M8B; conservatively block basin
        if(heroScene) { auto authored=m8cr3Obstacles(); obstacles.assign(authored.begin(),authored.end()); }
        if(jungleScene) obstacles=options.asset.filename()=="jungle-lake-r5-authored.glb"?jungleR5AuthoredObstacles():options.asset.filename()=="jungle-lake-r5-art.glb"?jungleR5ArtObstacles():isR4JungleScene(options.asset)?jungleR4Obstacles():jungleLakeObstacles();

    }
#endif
    Window window(!limit);
#ifdef __ANDROID__
    window.setExploration(options.explore);
    window.enableQualityMenu(options.explore);
    window.explorationTouch().setDiveEnabled(options.explore && isJungleScene(options.asset));
#endif
    if (options.reverseDrawOrder) std::ranges::reverse(scene);
    std::cout << "SDL video driver: " << SDL_GetCurrentVideoDriver() << '\n';
#ifdef __ANDROID__
    if (options.shaderDir.empty()) throw std::runtime_error("Missing APK shader directory");
    painter::mobile::PresentIntervals mobileIntervals(600);
    painter::quality::Settings qualitySettings;
    if(options.quality)qualitySettings.tier=*options.quality;
    qualitySettings.fps=options.fpsCap ? options.fpsCap : 30;
    qualitySettings.overlay=options.showOverlay;
    const char* qualityNotice=nullptr;
    double lastRenderMedian=-1;
    std::vector<double> updateTimings;updateTimings.reserve(300);
    auto logQuality=[&] {
        auto name=options.quality ? painter::quality::names[static_cast<unsigned>(*options.quality)].data() : "custom";
        __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_QUALITY tier=%s requested_scale=%u fps_cap=%u shadow=%u clouds=%d water=%d",name,options.renderScale,options.fpsCap,options.shadows?options.shadowSize:0,int(options.clouds),int(options.water));
    };
    auto saveQuality=[&]() noexcept {
      try {
        if(!options.quality)return true;
        auto temp=qualityFile;temp+=".tmp";
        {std::ofstream f(temp,std::ios::trunc);if(!f)return false;f<<"m8q1 "<<painter::quality::names[static_cast<unsigned>(*options.quality)]<<' '<<options.fpsCap<<' '<<int(qualitySettings.overlay)<<'\n';f.flush();if(!f)return false;}
        std::error_code ec;std::filesystem::rename(temp,qualityFile,ec);
        if(ec)__android_log_write(ANDROID_LOG_WARN,"PainterEngine","Failed to save quality settings");
        return !ec;
      } catch(...) { __android_log_write(ANDROID_LOG_WARN,"PainterEngine","Failed to save quality settings");return false; }
    };
    logQuality();
    painter::explore::Session<Device,Renderer> session;
    painter::explore::Retry retry;
    unsigned generation=0, stableFrames=0;
    auto initializeSession = [&] {
        session.rebuild([&] {
            auto device = std::make_unique<Device>();
            device->initialize(window, validationErrors);
            if (!generation) {
                std::ostringstream capabilities;
                painter::mobile::logCapabilities(device->physical, capabilities);
                painter::mobile::logText(capabilities.str());
            }
            return device;
        }, [&](Device& device) {
            auto renderer = std::make_unique<Renderer>(device, options.shaderDir);
            renderer->initialize(registry, materials, options.lighting, sceneLight, options.shadows ? options.shadowSize : 0, options.benchmark, options.painterly, options.hybrid, options.coverageMips, options.environment, shadowFitItems, options.explore, options.renderScale, options.forceComposite, options.softShadow, options.animeTone);
            renderer->setFpsCap(options.fpsCap);
            return renderer;
        });
        ++generation;
        __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_SESSION generation=%u initialized",generation);
    };
    initializeSession();
#else
    Device device;
    device.initialize(window, validationErrors);
    const char* base = SDL_GetBasePath();
    if (!base) throw std::runtime_error(std::string("SDL_GetBasePath: ") + SDL_GetError());
    Renderer renderer(device, std::filesystem::path(base) / "shaders");
    const auto initializationStart=std::chrono::steady_clock::now();
    renderer.initialize(registry, materials, options.lighting, sceneLight, options.shadows ? options.shadowSize : 0, options.benchmark, options.painterly, options.hybrid, options.coverageMips, options.environment, shadowFitItems, false, options.renderScale, options.forceComposite, options.softShadow, options.animeTone);
    renderer.setFpsCap(options.fpsCap);
    if(options.benchmark) std::cout << "Renderer initialization CPU ms " << std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-initializationStart).count() << "\n";
#endif
    std::vector<double> cpuFrames;

    uint64_t presented = 0;
    unsigned wsiAllocationRetries=0;
    bool suspended = false;
    auto previous = std::chrono::steady_clock::now();
    std::chrono::steady_clock::time_point nextDeadline{};
#ifdef __ANDROID__
    auto recoverSurface=[&](const VulkanError& e) {
        __android_log_print(ANDROID_LOG_WARN,"PainterEngine","PAINTER_RECOVERY generation=%u result=%d stage=%s",generation,int(e.result),e.what());
        __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_PHASE event=surface_loss value=%.6f",effects.phase);
        if (options.explore) { auto p=explorationPose(); __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_POSE event=surface_loss view=%s feet=%.4f,%.4f,%.4f eye=%.4f,%.4f,%.4f yaw=%.4f zoom=%.5f fov=%.5f","first",p.feet.x,p.feet.y,p.feet.z,p.eye.x,p.eye.y,p.eye.z,p.yaw,player.zoom(),player.verticalFov()); }
        window.cancelMobileInput();mobileIntervals.resetClock();mobileIntervals.clearSamples();
        session.reset();stableFrames=0;
        retry.lost(std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count());
        if(retry.exhausted())throw std::runtime_error("Surface recovery retries exhausted");
        previous=std::chrono::steady_clock::now();nextDeadline={};
    };
#endif
    while (!limit || presented < limit) {
        bool resized = false;
        CameraInput input;
        if (!window.poll(resized, suspended, input)) break;
        const auto now = std::chrono::steady_clock::now();
        auto pixels = window.drawableSize();
        bool zeroSize = !pixels.width || !pixels.height;
        if (zeroSize != suspended) std::cout << (zeroSize ? "Presentation suspended\n" : "Presentation resumed\n");
        resized = resized || suspended;
        suspended = zeroSize;
        if (suspended) {
            nextDeadline={}; previous=now;
#ifdef __ANDROID__
            mobileIntervals.resetClock();
#endif
            continue;
        }
#ifdef __ANDROID__
        if (!session) {
            nextDeadline={};
            const double t=std::chrono::duration<double>(now.time_since_epoch()).count();
            if (!retry.ready(t,true)) { SDL_Delay(25); continue; }
            try { initializeSession(); }
            catch (const AndroidSurfaceUnavailable& e) {
                retry.lost(t);
                __android_log_print(ANDROID_LOG_WARN,"PainterEngine","PAINTER_RECOVERY stage=surface_create attempt=%u error=%s",retry.attempts(),e.what());
                if (retry.exhausted()) throw;
                continue;
            } catch (const VulkanError& e) {
                if (e.result != VK_ERROR_SURFACE_LOST_KHR) throw;
                retry.lost(t);
                __android_log_print(ANDROID_LOG_WARN,"PainterEngine","PAINTER_RECOVERY stage=initialize attempt=%u result=%d",retry.attempts(),int(e.result));
                if (retry.exhausted()) throw;
                continue;
            }
            previous=std::chrono::steady_clock::now();
            continue;
        }
#endif
        if(options.fpsCap && nextDeadline.time_since_epoch().count() && now<nextDeadline) {
            auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(nextDeadline-now).count();
            SDL_Delay(static_cast<Uint32>(std::clamp<int64_t>(ms,1,8)));continue;
        }
        const float seconds=std::chrono::duration<float>(now-previous).count();previous=now;
#ifdef __ANDROID__
        const auto updateStart=std::chrono::steady_clock::now();
        if(options.explore) {
            auto action=window.takeQualityAction();
            using painter::quality::Action;
            if(action!=Action::none){
                try {
                    if(action==Action::automatic) {
                        __android_log_write(ANDROID_LOG_INFO,"PainterEngine","Adaptive resolution unavailable until reliable work-timing validation");
                    } else if(action==Action::overlay) {
                        qualitySettings.overlay=!qualitySettings.overlay;options.showOverlay=qualitySettings.overlay;qualityNotice=saveQuality()?nullptr:"SAVE FAILED";
                    } else if(action==Action::fps30 || action==Action::fps60) {
                        qualitySettings.fps=action==Action::fps30?30:60;options.fpsCap=qualitySettings.fps;session.renderer().setFpsCap(options.fpsCap);nextDeadline={};mobileIntervals.resetClock();mobileIntervals.clearSamples();updateTimings.clear();lastRenderMedian=-1;qualityNotice=saveQuality()?nullptr:"SAVE FAILED";logQuality();
                    } else if(action>=Action::low && action<=Action::ultra) {
                        auto tier=static_cast<painter::quality::Tier>(static_cast<unsigned>(action)-static_cast<unsigned>(Action::low));
                        auto preset=painter::quality::get(tier);
                        if(options.painterly||options.hybrid)throw std::invalid_argument("Quality menu requires standard art mode");
                        if(resized || !session.renderer().qualityChangeReady())throw std::invalid_argument("Quality change deferred during surface recreation");
                        bool water=options.environment.enabled && preset.water && hasWaterScene(options.asset);
                        unsigned waterCount=0;
                        if(water)for(const auto& item:scene)if(registry.at(item.mesh).name=="m8b_water_surface") {validateWaterSurface(registry.at(item.mesh),item,materials.material(item.material));++waterCount;}
                        if(water && waterCount!=1)throw std::invalid_argument("Expected exactly one valid water surface");
                        session.renderer().applyRenderQuality(preset.scalePercent,options.shadows?preset.shadowSize:0);
                        for(auto& item:scene)if(registry.at(item.mesh).name=="m8b_water_surface") { item.water=water; item.lakeWater=isJungleScene(options.asset); }
                        options.quality=tier;qualitySettings.tier=tier;options.renderScale=preset.scalePercent;
                        options.shadowSize=preset.shadowSize;options.clouds=options.environment.enabled&&preset.clouds;options.water=water;
                        effects.clouds=options.clouds?1.f:0.f;effects.water=water?1.f:0.f;
                        if(!options.fpsCap)options.fpsCap=30;qualitySettings.fps=options.fpsCap;session.renderer().setFpsCap(options.fpsCap);
                        nextDeadline={};mobileIntervals.resetClock();mobileIntervals.clearSamples();updateTimings.clear();lastRenderMedian=-1;qualityNotice=saveQuality()?nullptr:"SAVE FAILED";logQuality();
                        __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_QUALITY_COMMIT wsi=%llu cpu_ms=%.3f image_peak_bytes=%llu",static_cast<unsigned long long>(session.renderer().wsiGeneration()),session.renderer().lastQualityMs(),static_cast<unsigned long long>(session.renderer().lastQualityImagePeakBytes()));
                    }
                } catch(const VulkanError& e) {
                    if(e.result==VK_ERROR_SURFACE_LOST_KHR){recoverSurface(e);continue;}
                    if(e.result!=VK_ERROR_OUT_OF_HOST_MEMORY && e.result!=VK_ERROR_OUT_OF_DEVICE_MEMORY && e.result!=VK_ERROR_OUT_OF_POOL_MEMORY && e.result!=VK_ERROR_FRAGMENTED_POOL && e.result!=VK_ERROR_FORMAT_NOT_SUPPORTED && e.result!=VK_ERROR_TOO_MANY_OBJECTS)throw;
                    qualityNotice="CHANGE FAILED";__android_log_print(ANDROID_LOG_ERROR,"PainterEngine","Quality change rejected: %s",e.what());
                } catch(const std::bad_alloc& e) {
                    qualityNotice="CHANGE FAILED";__android_log_print(ANDROID_LOG_ERROR,"PainterEngine","Quality change rejected: %s",e.what());
                } catch(const painter::quality::QualityUnavailable& e) {
                    qualityNotice="CHANGE FAILED";__android_log_print(ANDROID_LOG_WARN,"PainterEngine","Quality change rejected: %s",e.what());
                } catch(const std::invalid_argument& e) {
                    qualityNotice="CHANGE FAILED";__android_log_print(ANDROID_LOG_WARN,"PainterEngine","Quality change rejected: %s",e.what());
                }
            }
        }
        std::span<const painter::explore::HudVertex> hudVertices;
        if (options.explore) {
            auto before=player.feet(); auto controls=window.explorationTouch().consume();
            bool wasGrounded=player.grounded(); float previousVerticalVelocity=player.verticalVelocity();
            auto movement=controls;
            const bool swimming = isR4JungleScene(options.asset) ? lakeR4.swimming : lakeSwim.swimming();
            if(swimming) { movement.forward*=.55f;movement.right*=.55f;movement.run=false;movement.jump=false; }
            player.update(movement, seconds, player.groundHeight());
            auto candidate=player.feet();
            const bool r4=isR4JungleScene(options.asset);
            const bool inLake=!r4 && isJungleScene(options.asset) && LakeSwim::contains(candidate);
            auto floor=r4 && swimming ? floorAt(candidate,walkable,0.f,10.f,10.f) : (inLake ? std::optional<float>(-.14f) : floorAt(candidate,walkable,player.groundHeight()));
            auto collisionBefore=before,collisionCandidate=candidate;
            if(r4 && swimming){collisionBefore.y=collisionCandidate.y=-.25f;}
            else if(r4 && floor) collisionCandidate.y=*floor;
            if (!controls.reset && (!floor || walkBlocked(collisionBefore,collisionCandidate,obstacles))) {
                candidate.x=before.x; candidate.z=before.z;
                player.resolveFeet(candidate,true);
            } else if(!controls.reset && floor) { player.setGroundHeight(*floor); }
            const bool previouslySwimming=lakeSwim.swimming(),previouslyUnderwater=lakeSwim.underwater();
            if(r4) {
                const bool wasSwimming=lakeR4.swimming,wasUnderwater=lakeR4.underwater;
                auto feet=player.feet(); auto pose=player.pose();
                lakeR4.update(feet.x,feet.z,player.groundHeight(),pose.eye.y,seconds,controls.dive,controls.jump&&wasSwimming,controls.reset);
                effects.reserved=lakeR4.underwater?4.f:3.f;
                const float dt=std::clamp(seconds,0.f,.05f);
                float speed=dt>1e-5f?std::hypot(feet.x-before.x,feet.z-before.z)/dt:0.f;
                auto event=lakeInteraction.update(dt,feet.x,feet.z,before.y,feet.y,player.groundHeight(),speed,std::max(0.f,-previousVerticalVelocity),lakeR4.swimming,lakeR4.underwater,controls.reset);
                for(size_t i=0;i<lakeRipples.size();++i){auto ring=lakeInteraction.ripples()[i];lakeRipples[i]={ring.x,ring.z,ring.age,ring.strength};}
                if(event.event!=painter::water::Event::none){
                    const char* kind=event.event==painter::water::Event::impact?"impact":event.event==painter::water::Event::wade?"wade":"stroke";
                    __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_RIPPLE kind=%s strength=%.3f speed=%.3f fall=%.3f",kind,event.strength,speed,std::max(0.f,-previousVerticalVelocity));
                }
                if(wasSwimming!=lakeR4.swimming || wasUnderwater!=lakeR4.underwater)
                    __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_LAKE swimming=%d underwater=%d floor=%.3f eye=%.3f",int(lakeR4.swimming),int(lakeR4.underwater),player.groundHeight(),lakeR4.eye);
            } else if(isJungleScene(options.asset)) {
                lakeSwim.update(player.feet(),seconds,controls.dive,controls.jump,controls.reset);
                effects.reserved=lakeSwim.underwater()?2.f:1.f;
                auto splash=lakeSwim.splashPosition();
                session.renderer().setLakeSplash({splash.x,splash.y,lakeSwim.splashAge(),lakeSwim.splashAge()<3.f?1.f:0.f});
                if(previouslySwimming!=lakeSwim.swimming() || previouslyUnderwater!=lakeSwim.underwater())
                    __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_LAKE swimming=%d underwater=%d",int(lakeSwim.swimming()),int(lakeSwim.underwater()));
            }
            if (!controls.reset && wasGrounded && !player.grounded())
                __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_JUMP event=takeoff feet_y=%.4f",player.feet().y);
            else if (!controls.reset && !wasGrounded && player.grounded())
                __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_JUMP event=land feet_y=%.4f",player.feet().y);
            else if (previousVerticalVelocity>0 && player.verticalVelocity()<=0 && !player.grounded())
                __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_JUMP event=apex height=%.4f feet_y=%.4f",player.jumpHeight(),player.feet().y);
            auto pose=explorationPose();
            if (controls.zoomLog != 0.f || controls.reset) __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_POSE event=%s view=%s feet=%.4f,%.4f,%.4f eye=%.4f,%.4f,%.4f yaw=%.4f", controls.reset ? "reset" : "zoom", "first",pose.feet.x,pose.feet.y,pose.feet.z,pose.eye.x,pose.eye.y,pose.eye.z,pose.yaw);
            camera.setView({pose.eye.x,pose.eye.y,pose.eye.z},{pose.target.x,pose.target.y,pose.target.z});
            camera.setVerticalFov(player.verticalFov());
            if (controls.zoomLog != 0.f || controls.reset) __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_ZOOM factor=%.5f fov=%.5f",player.zoom(),player.verticalFov());
            auto& touch=window.explorationTouch();
            hud.aspect=touch.layout().aspect; hud.rotation=session.renderer().surfaceRotation();
            if(window.qualityMenuOpen()) painter::quality::menu(hud,qualitySettings,options.quality.has_value(),options.fpsCap!=0,session.renderer().effectiveScale(),lastRenderMedian,session.renderer().lastGpuMs(),session.renderer().displayHz(),qualityNotice);
            else {
                hud.build(touch,player.zoom(),r4?lakeR4.swimming:lakeSwim.swimming(),r4?lakeR4.diving:lakeSwim.diving());
                hud.rect(.61f,.15f,.07f,.10f,{.035f,.045f,.06f,.72f});hud.text({.645f,.20f},"SET",.008f);
                if(qualitySettings.overlay)painter::quality::overlay(hud,session.renderer().effectiveScale(),options.fpsCap,lastRenderMedian,session.renderer().lastGpuMs(),session.renderer().displayHz());
            }
            hudVertices=hud.vertices;
        } else
#endif
        if (!limit) camera.update(input, seconds);
        if (options.artSweep) {
            const float t=std::min(float(presented)/float(std::max<uint64_t>(1,limit-1)),1.0f);
            camera.setView(glm::mix(glm::vec3(3.f,2.4f,5.3f),glm::vec3(10.4f,6.5f,18.f),t),{0,1,0});
        }
        if(!options.fixedPhase && (options.clouds||options.water))effects.phase=m8b::advance(effects.phase,std::max(0.f,seconds));
        if(!options.fixedPhase && options.water && isR4JungleScene(options.asset)) windPhase=std::fmod(windPhase+std::clamp(seconds,0.f,.05f)*options.lakeWindStrength*.8f,m8b::tau);
        if(isR4JungleScene(options.asset)) {
#ifdef __ANDROID__
            session.renderer().setLakeDynamics({.8f,.6f,options.lakeWindStrength,windPhase},lakeRipples);
#else
            renderer.setLakeDynamics({.8f,.6f,options.lakeWindStrength,windPhase},lakeRipples);
#endif
        }
#ifdef __ANDROID__
        session.renderer().setEffects(effects);
#else
        renderer.setEffects(effects);
#endif
#ifdef __ANDROID__
        if(options.benchmark) {
            double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-updateStart).count();updateTimings.push_back(ms);
            if(updateTimings.size()>=300){painter::mobile::logFrameSummary("cpu_update",painter::mobile::summarize(updateTimings,options.fpsCap?1000.0/options.fpsCap:1000.0/30));updateTimings.clear();}
        }
#endif
        const auto frameStart=std::chrono::steady_clock::now();
#ifdef __ANDROID__
        bool drawn=false;
        try { drawn=session.renderer().draw(pixels,resized,camera,scene,hudVertices); }
        catch (const VulkanError& e) {
            if((e.result==VK_ERROR_OUT_OF_HOST_MEMORY || e.result==VK_ERROR_OUT_OF_DEVICE_MEMORY) && !session.renderer().wsiGeneration() && ++wsiAllocationRetries<=4) {
                __android_log_print(ANDROID_LOG_WARN,"PainterEngine","PAINTER_RECOVERY stage=wsi_allocation attempt=%u result=%d",wsiAllocationRetries,int(e.result));
                previous=std::chrono::steady_clock::now();nextDeadline={};SDL_Delay(150);continue;
            }
            if (e.result != VK_ERROR_SURFACE_LOST_KHR) throw;
            recoverSurface(e);
            continue;
        } catch(const std::bad_alloc&) {
            if(!session.renderer().wsiGeneration() && ++wsiAllocationRetries<=4) {
                __android_log_print(ANDROID_LOG_WARN,"PainterEngine","PAINTER_RECOVERY stage=wsi_host_allocation attempt=%u",wsiAllocationRetries);
                previous=std::chrono::steady_clock::now();nextDeadline={};SDL_Delay(150);continue;
            }
            throw;
        }
        if (drawn && ++stableFrames == 1) {
            __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_SESSION generation=%u first_frame",generation);
            __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_PHASE event=first_frame value=%.6f",effects.phase);
            if (options.explore) { auto p=explorationPose(); __android_log_print(ANDROID_LOG_INFO,"PainterEngine","PAINTER_POSE event=first_frame view=%s feet=%.4f,%.4f,%.4f eye=%.4f,%.4f,%.4f yaw=%.4f zoom=%.5f fov=%.5f","first",p.feet.x,p.feet.y,p.feet.z,p.eye.x,p.eye.y,p.eye.z,p.yaw,player.zoom(),player.verticalFov()); }
        }
        if (stableFrames == 60) retry.stable();
        if (drawn) {
            wsiAllocationRetries=0;
#else
        bool drawn=false;
        try { drawn=renderer.draw(pixels, resized, camera, scene); }
        catch(const VulkanError& e) {
            if((e.result==VK_ERROR_OUT_OF_HOST_MEMORY || e.result==VK_ERROR_OUT_OF_DEVICE_MEMORY) && !renderer.wsiGeneration() && ++wsiAllocationRetries<=4) {
                std::cerr << "WSI allocation retry " << wsiAllocationRetries << ": " << e.what() << '\n';
                previous=std::chrono::steady_clock::now();nextDeadline={};SDL_Delay(150);continue;
            }
            throw;
        } catch(const std::bad_alloc&) {
            if(!renderer.wsiGeneration() && ++wsiAllocationRetries<=4) {
                std::cerr << "WSI host allocation retry " << wsiAllocationRetries << '\n';
                previous=std::chrono::steady_clock::now();nextDeadline={};SDL_Delay(150);continue;
            }
            throw;
        }
        if (drawn) {
            wsiAllocationRetries=0;
#endif
            ++presented;
            if(options.fpsCap){
                auto t=std::chrono::steady_clock::now();
                auto period=std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(1.0/options.fpsCap));
                if(nextDeadline.time_since_epoch().count()==0 || t>nextDeadline+period) nextDeadline=t;
                nextDeadline+=period;
            }
#ifdef __ANDROID__
            if (presented > 30) {
                using Millis=std::chrono::duration<double,std::milli>;
                mobileIntervals.presented(Millis(std::chrono::steady_clock::now().time_since_epoch()).count());
                if (mobileIntervals.samples().size()>=300) {
                    auto summary=painter::mobile::summarize(mobileIntervals.samples(),options.fpsCap?1000.0/options.fpsCap:1000.0/30.0);
                    lastRenderMedian=summary.median;painter::mobile::logFrameSummary("wall",summary);
                    mobileIntervals.clearSamples();
                }
            }
#endif
#ifndef __ANDROID__
            if(options.benchmark && presented>30) cpuFrames.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-frameStart).count());
#endif
        }
        else SDL_Delay(8);
    }
#ifdef __ANDROID__
    if (!mobileIntervals.samples().empty())
        painter::mobile::logFrameSummary("wall",painter::mobile::summarize(mobileIntervals.samples(),1000.0/30.0));
#endif
#ifdef __ANDROID__
    if (session) { session.renderer().waitIdle(); session.renderer().reportTimings(); }
#else
    renderer.waitIdle();
    renderer.reportTimings();
#endif
    if(!cpuFrames.empty()) {std::sort(cpuFrames.begin(),cpuFrames.end());std::cout << "CPU draw-call wall ms: samples " << cpuFrames.size() << ", median " << cpuFrames[cpuFrames.size()/2] << ", p95 " << cpuFrames[std::min(cpuFrames.size()-1,cpuFrames.size()*95/100)] << "\n";}
    std::cout << "Presented " << presented << " frames\n";
    if (limit && presented < limit) throw std::runtime_error("Window closed before frame limit");
}
}

int main(int argc, char** argv) {
    try {
        std::atomic_uint validationErrors{};
        run(parse(argc, argv), validationErrors);
        if (auto count = validationErrors.load()) {
            std::cerr << count << " validation warnings or errors\n";
            return 1;
        }
        return 0;
    } catch (const std::exception& error) {
#ifdef __ANDROID__
        __android_log_write(ANDROID_LOG_ERROR,"PainterEngine",error.what());
#endif
        std::cerr << error.what() << '\n';
        return 1;
    }
}
