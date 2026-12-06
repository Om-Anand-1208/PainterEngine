#pragma once
#include <glm/glm.hpp>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <cstdint>

// Two vec4s occupy 32 bytes at push-constant offset 80.
struct alignas(16) ArtProfile {
    glm::vec4 scales{0.0f,2.5f,18.0f,0.45f}; // strength, coarse scale, fine scale, variation
    glm::vec4 style{0.0f,1.0f,0.0f,0.0f}; // profile, aspect, integer seed, reserved
};
static_assert(sizeof(ArtProfile)==32 && alignof(ArtProfile)==16 && offsetof(ArtProfile,style)==16);
inline void validateArt(const ArtProfile& a) {
    for(int i=0;i<4;++i) if(!std::isfinite(a.scales[i]) || !std::isfinite(a.style[i])) throw std::invalid_argument("Nonfinite artistic profile");
    if(a.scales.x<0 || a.scales.x>1 || a.scales.y<.05f || a.scales.y>64 || a.scales.z<.05f || a.scales.z>64 || a.scales.w<0 || a.scales.w>1 || a.style.x<0 || a.style.x>3 || std::floor(a.style.x)!=a.style.x || a.style.y<.25f || a.style.y>4 || a.style.z<0 || a.style.z>65535 || std::floor(a.style.z)!=a.style.z || a.style.w!=0)
        throw std::invalid_argument("Artistic profile out of range");
}

enum class ArtPreset { Neutral, Stone, Foliage, Wood };
inline ArtProfile makeArtPreset(ArtPreset preset, uint32_t seed = 0) {
    if (seed > 65535) throw std::invalid_argument("Art seed out of range");
    ArtProfile result;
    switch(preset) {
    case ArtPreset::Neutral: break;
    case ArtPreset::Stone: result.scales={.85f,2.5f,16.f,.8f}; result.style={1,1,float(seed),0}; break;
    case ArtPreset::Foliage: result.scales={.9f,3.5f,22.f,.9f}; result.style={2,1,float(seed),0}; break;
    case ArtPreset::Wood: result.scales={.85f,1.8f,18.f,.8f}; result.style={3,3.5f,float(seed),0}; break;
    default: throw std::invalid_argument("Unknown artistic preset");
    }
    validateArt(result);
    return result;
}
