#!/usr/bin/env python3
"""Candidate host edits AFTER patch_fps.py. Review the diff; never apply blindly.
Anchors intentionally fail closed. Does not change historical asset source files.
"""
import argparse,difflib
from pathlib import Path
HERE=Path(__file__).resolve().parent
RULES={
 'src/scene/Lighting.hpp':[
 ('#include "scene/Atmosphere.hpp"','#include "scene/Atmosphere.hpp"\n#include "scene/Effects.hpp"'),
 ('    m8a::Tail environment{};','    m8a::Tail environment{};\n    m8b::Effects effects{};'),
 ('sizeof(FrameUniform)==304','sizeof(FrameUniform)==320'),
 ('static_assert(offsetof(FrameUniform,environment)==176);','static_assert(offsetof(FrameUniform,environment)==176 && offsetof(FrameUniform,effects)==304);')],
 'src/scene/Scene.hpp': [('    ArtProfile art{};','    ArtProfile art{};\n    bool water{}; // Explicit opt-in scene tag, not inferred from colour.')],
 'src/render/Renderer.hpp':[
 ('    void waitIdle();','    void setEffects(m8b::Effects e) { effects_=m8b::validated(e); }\n    void waitIdle();'),
 ('    m8a::Config environment_{};','    m8a::Config environment_{};\n    m8b::Effects effects_{};')],
 'src/render/Renderer.cpp': [('    uniform.lightViewProjection = lightViewProjection;','    uniform.lightViewProjection = lightViewProjection;\n    uniform.effects = effects_;')],
 'src/render/Pipeline.cpp': [('material.alphaCutoff, material.factor[3], 0.f);','material.alphaCutoff, material.factor[3], item.water ? 1.f : 0.f);')],
 'src/render/ShadowPass.cpp': [('    for(const auto& item:items) {','    for(const auto& item:items) {\n        if(item.water) continue; // Opaque stylized water receives, does not cast.')] ,
 'src/main.cpp':[
 ('    bool localShadowFit{};','    bool localShadowFit{};\n    bool animeDaylight{},clouds{},water{};\n    std::optional<float> fixedPhase;'),
 ('#include <limits>','#include <limits>\n#include <optional>\n#include <cstdlib>\n#include <cerrno>'),
 ('        if (flag == "--environment" && i + 1 < argc) {','''        if (flag == "--daylight-style" && i + 1 < argc) {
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
        if (flag == "--environment" && i + 1 < argc) {'''),
 ('    m8a::validated(options.environment);','''    if ((options.animeDaylight||options.clouds||options.water)&&!options.environment.enabled) throw std::runtime_error("M8B requires daylight environment");
    if (options.water&&(options.painterly||options.hybrid||options.asset.empty())) throw std::runtime_error("M8B water requires standard lit/shadow and an asset");
    if(options.animeDaylight){options.environment.horizon=m8b::horizon;options.environment.zenith=m8b::zenith;if(!options.fogSpecified)options.environment.density=.012f;}
    m8a::validated(options.environment);'''),
 # before shadow-fit calculation, after ordinary scene creation and artistic profile assignment
 ('    std::vector<DrawItem> shadowFitItems;','''    LightConfig sceneLight{};
    if(options.animeDaylight){sceneLight.ambient={m8b::ambient[0],m8b::ambient[1],m8b::ambient[2]};sceneLight.direct={m8b::direct[0],m8b::direct[1],m8b::direct[2]};}
    m8b::Effects effects{options.fixedPhase.value_or(0.f),options.clouds?1.f:0.f,options.water?1.f:0.f,0.f};
    if(options.water){
        unsigned count=0;
        for(auto& item:scene)if(registry.at(item.mesh).name=="m8b_water_surface"){
            const auto& mat=materials.material(item.material);
            if(mat.alphaMode!=AlphaMode::Opaque || mat.doubleSided)throw std::runtime_error("Water requires opaque single-sided material");
            item.water=true;++count;
        }
        if(count!=1)throw std::runtime_error("Expected exactly one authored water surface");
    }
    std::vector<DrawItem> shadowFitItems;'''),
 ('options.lighting, {}, options.shadows ? options.shadowSize : 0','options.lighting, sceneLight, options.shadows ? options.shadowSize : 0',2),
 ('        const auto frameStart=std::chrono::steady_clock::now();','''        if(!options.fixedPhase && (options.clouds||options.water))effects.phase=m8b::advance(effects.phase,std::max(0.f,seconds));
#ifdef __ANDROID__
        session.renderer().setEffects(effects);
#else
        renderer.setEffects(effects);
#endif
        const auto frameStart=std::chrono::steady_clock::now();'''),
 ('        if (options.asset.filename() != "valley-courtyard.glb") throw std::runtime_error("Exploration currently requires the valley courtyard");','''        const bool poolScene=options.asset.filename()=="pool-courtyard.glb";
        if (!poolScene && options.asset.filename() != "valley-courtyard.glb") throw std::runtime_error("Exploration requires valley or pool courtyard");'''),
 ('                   {{-2.9f,0,-.85f},{-2.2f,2.f,-.15f}},{{2.7f,0,-2.6f},{3.3f,2.f,-2.f}}};','''                   {{-2.9f,0,-.85f},{-2.2f,2.f,-.15f}},{{2.7f,0,-2.6f},{3.3f,2.f,-2.f}}};
        if(poolScene) obstacles={{{-6,0,-6},{6,.38f,-5.7f}},{{-6,0,-5.7f},{-5.7f,.38f,6}},{{5.7f,0,-5.7f},{6,.38f,6}},
            {{-5.36f,0,-5.16f},{-4.64f,2.8f,-4.44f}},{{-2.86f,0,-5.16f},{-2.14f,2.8f,-4.44f}},{{2.14f,0,-5.16f},{2.86f,2.8f,-4.44f}},{{4.64f,0,-5.16f},{5.36f,2.8f,-4.44f}},{{-1.73f,0,-5.12f},{-1.27f,2,-4.48f}},{{1.27f,0,-5.12f},{1.73f,2,-4.48f}},
            {{-3.3f,-1,-2.3f},{3.3f,3,2.3f}}}; // no swimming in M8B; conservatively block basin
''')],
 'android/app/src/main/java/org/painterengine/mobile/PainterActivity.java':[
 ('"valley","arch","tree","temple","valley"','"valley","arch","tree","temple","valley","pool"'),
 ('run.equals("interactive") && scene.equals("valley")','run.equals("interactive") && (scene.equals("valley")||scene.equals("pool"))'),
 ('scene.equals("temple") ? "classical-temple.glb" : "valley-courtyard.glb"','scene.equals("temple") ? "classical-temple.glb" : scene.equals("pool") ? "pool-courtyard.glb" : "valley-courtyard.glb"'),
 ('            if(explore.equals("on")) args.add("--explore");','''            if(explore.equals("on")) args.add("--explore");
            // Old presets remain off by default. Pool is the new opt-in demo.
            String effects=preset("painter_effects",scene.equals("pool")&&atmosphere.equals("daylight")?"all":"off","off","clouds","water","all");
            String style=preset("painter_daylight_style",scene.equals("pool")&&atmosphere.equals("daylight")?"anime":"classic","classic","anime");
            args.addAll(Arrays.asList("--daylight-style",style,"--clouds",effects.equals("clouds")||effects.equals("all")?"on":"off","--water",effects.equals("water")||effects.equals("all")?"on":"off"));
            Log.i("PainterEngine","PAINTER_EFFECTS mode="+effects+" style="+style);''')],
 'android/app/src/main/java/org/painterengine/mobile/PainterAssets.java': [('"scenes/arch.glb","scenes/tree.glb"','"scenes/pool-courtyard.glb","scenes/arch.glb","scenes/tree.glb"')],
 'scripts/package-android.sh': [("('shaders/hud.frag.spv','build/android-arm64/shaders/hud.frag.spv')]:", "('shaders/hud.frag.spv','build/android-arm64/shaders/hud.frag.spv'),('scenes/pool-courtyard.glb','assets/demo/m8b/pool-courtyard.glb')]:")]
}
def transform(path,s):
    for old,new,*n in RULES[path]:
        count=n[0] if n else 1
        if s.count(old)!=count:raise ValueError(f'{path}: expected {count}, found {s.count(old)}: {old[:120]!r}')
        s=s.replace(old,new)
    return s

def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path.cwd());p.add_argument('--apply',action='store_true');a=p.parse_args();result={}
    for name in RULES:
        path=a.root/name;old=path.read_text();new=transform(name,old);result[path]=new
        print(''.join(difflib.unified_diff(old.splitlines(True),new.splitlines(True),fromfile=name,tofile=name)),end='')
    dest=a.root/'src/scene/Effects.hpp'
    if dest.exists():raise FileExistsError(dest)
    if a.apply:
        for path,new in result.items():path.write_text(new)
        dest.write_text((HERE/'effects.hpp').read_text())
if __name__=='__main__':main()
