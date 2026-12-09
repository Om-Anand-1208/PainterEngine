#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <cstddef>
namespace m8b {
inline constexpr float tau=6.283185307179586f;
// Packed std140 vec4: phase radians, clouds strength, water enable, R3 mist (1) or underwater (2), R4 mist (3) or underwater (4).
struct alignas(16) Effects { float phase{},clouds{},water{},reserved{}; };
static_assert(sizeof(Effects)==16 && alignof(Effects)==16 && offsetof(Effects,water)==8);
inline Effects validated(Effects e){if(!std::isfinite(e.phase)||e.phase<0||e.phase>tau||!std::isfinite(e.clouds)||e.clouds<0||e.clouds>1||(e.water!=0&&e.water!=1)||(e.reserved!=0&&e.reserved!=1&&e.reserved!=2&&e.reserved!=3&&e.reserved!=4))throw std::invalid_argument("invalid M8B effects");return e;}
// Advance only while foreground and simulation is running. Keep this CPU state
// outside GPU recovery session. A fixed phase overrides it for reproducible tests.
inline float advance(float phase,float dt){if(!std::isfinite(phase)||!std::isfinite(dt)||phase<0||phase>tau||dt<0)throw std::invalid_argument("invalid animation time");return std::fmod(phase+std::min(dt,.05f)*tau/120.f,tau);}
using RGB=std::array<float,3>;
inline constexpr RGB ambient{.24f,.32f,.43f},direct{.72f,.60f,.40f},horizon{.62f,.75f,.87f},zenith{.06f,.27f,.64f};
inline float smooth(float lo,float hi,float x){float t=std::clamp((x-lo)/(hi-lo),0.f,1.f);return t*t*(3-2*t);}
inline float fresnel(float nDotView){float t=1-std::clamp(nDotView,0.f,1.f);float t2=t*t;return .04f+.96f*t2*t2*t;}
inline float ripple(float x,float z,float phase){return .5f*std::sin(5*x+3*z+12*phase)+.5f*std::sin(-2*x+7*z-7*phase);}
}
