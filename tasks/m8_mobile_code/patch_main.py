'''Generate a reviewable unified diff for current main.cpp; never edit it.'''
import argparse,difflib,pathlib
def patch(s):
    def replace(old,new):
        nonlocal s
        if s.count(old)!=1:raise ValueError("Source anchor mismatch: "+old[:90])
        s=s.replace(old,new)
    replace('#include "render/Renderer.hpp"', '''#include "render/Renderer.hpp"
#ifdef __ANDROID__
#include "platform/mobile/vulkan_capabilities.hpp"
#include "platform/mobile/android_log.hpp"
#endif''')
    replace('    std::filesystem::path asset;','''    std::filesystem::path asset;
#ifdef __ANDROID__
    std::filesystem::path shaderDir;
#endif''')
    replace('        std::string_view flag(argv[i]);','''        std::string_view flag(argv[i]);
#ifdef __ANDROID__
        if (flag == "--shader-dir" && i + 1 < argc) {
            options.shaderDir = argv[++i];
            if (options.shaderDir.empty()) throw std::runtime_error("Empty shader directory");
            continue;
        }
#endif''')
    replace('    const char* base = SDL_GetBasePath();\n    if (!base) throw std::runtime_error(std::string("SDL_GetBasePath: ") + SDL_GetError());\n    Renderer renderer(device, std::filesystem::path(base) / "shaders");','''#ifdef __ANDROID__
    if (options.shaderDir.empty()) throw std::runtime_error("Missing APK shader directory");
    std::ostringstream capabilities;
    painter::mobile::logCapabilities(device.physical, capabilities);
    painter::mobile::logText(capabilities.str());
    Renderer renderer(device, options.shaderDir);
    painter::mobile::PresentIntervals mobileIntervals(600);
#else
    const char* base = SDL_GetBasePath();
    if (!base) throw std::runtime_error(std::string("SDL_GetBasePath: ") + SDL_GetError());
    Renderer renderer(device, std::filesystem::path(base) / "shaders");
#endif''')
    replace('        if (suspended) continue;', '''        if (suspended) {
#ifdef __ANDROID__
            mobileIntervals.resetClock();
#endif
            continue;
        }''')
    replace('            ++presented;','''            ++presented;
#ifdef __ANDROID__
            if (presented > 30) {
                using Millis=std::chrono::duration<double,std::milli>;
                mobileIntervals.presented(Millis(std::chrono::steady_clock::now().time_since_epoch()).count());
                if (mobileIntervals.samples().size()>=300) {
                    painter::mobile::logFrameSummary("wall",painter::mobile::summarize(mobileIntervals.samples(),1000.0/30.0));
                    mobileIntervals.clearSamples();
                }
            }
#endif''')
    replace('    renderer.waitIdle();','''#ifdef __ANDROID__
    if (!mobileIntervals.samples().empty())
        painter::mobile::logFrameSummary("wall",painter::mobile::summarize(mobileIntervals.samples(),1000.0/30.0));
#endif
    renderer.waitIdle();''')
    return s
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("main",type=pathlib.Path);a=p.parse_args()
    old=a.main.read_text();new=patch(old)
    print("".join(difflib.unified_diff(old.splitlines(True),new.splitlines(True),
        fromfile="a/src/main.cpp",tofile="b/src/main.cpp")),end="")
