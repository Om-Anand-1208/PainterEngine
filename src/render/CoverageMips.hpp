#pragma once
// Standalone C++20 reference for an opt-in, factor=1/cutoff=.5 MASK image.
// No Vulkan dependencies. Keep the unadjusted chain separate from corrected levels.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <stdexcept>
#include <vector>
namespace foliage_mips {
struct Level { uint32_t width{}, height{}; std::vector<uint8_t> rgba; };
struct Coverage { size_t kept{}, total{}; double fraction() const { return double(kept)/double(total); } };
inline bool power2(uint32_t x) { return x && !(x & (x-1)); }
inline size_t checkedBytes(uint32_t w, uint32_t h) {
    if (!power2(w) || !power2(h) || w>4096 || h>4096) throw std::invalid_argument("prototype requires power-of-two axes <=4096");
    return size_t(w)*h*4;
}
inline void validate(const Level& l) { if(l.rgba.size()!=checkedBytes(l.width,l.height)) throw std::invalid_argument("invalid RGBA byte count"); }
inline double linear(uint8_t c) { double s=c/255.0; return s<=.04045?s/12.92:std::pow((s+.055)/1.055,2.4); }
inline uint8_t quantize(double c) { return uint8_t(std::lround(std::clamp(c,0.,1.)*255.)); }
inline uint8_t srgb(double c) { c=std::clamp(c,0.,1.); return quantize(c<=.0031308?12.92*c:1.055*std::pow(c,1./2.4)-.055); }
inline Coverage coverage(const Level& l) { validate(l); Coverage c{0,l.rgba.size()/4};for(size_t i=3;i<l.rgba.size();i+=4)c.kept+=l.rgba[i]>=128;return c; }
inline Level downsample(const Level& src) {
    validate(src); Level out{std::max(1u,src.width/2),std::max(1u,src.height/2),{}};
    out.rgba.resize(checkedBytes(out.width,out.height));
    const uint32_t sx=src.width>1?2:1, sy=src.height>1?2:1; const double count=sx*sy;
    for(uint32_t y=0;y<out.height;++y)for(uint32_t x=0;x<out.width;++x){
        double a=0; std::array<double,3> premul{}, straight{};
        for(uint32_t j=0;j<sy;++j)for(uint32_t i=0;i<sx;++i){
            auto p=(size_t(y*sy+j)*src.width+x*sx+i)*4;double weight=src.rgba[p+3]/255.;a+=weight;
            for(size_t c=0;c<3;++c){double v=linear(src.rgba[p+c]);premul[c]+=v*weight;straight[c]+=v;}
        }
        auto p=(size_t(y)*out.width+x)*4;
        for(size_t c=0;c<3;++c)out.rgba[p+c]=srgb(a>0?premul[c]/a:straight[c]/count);
        out.rgba[p+3]=quantize(a/count);
    }
    return out;
}
struct Adjustment { unsigned threshold{128}; Coverage before{}, after{}; };
inline Adjustment adjust(Level& l, double target) {
    if(!std::isfinite(target)||target<0||target>1)throw std::invalid_argument("invalid target coverage");
    validate(l); std::array<size_t,256> histogram{};
    for(size_t i=3;i<l.rgba.size();i+=4)++histogram[l.rgba[i]];
    const Coverage before=coverage(l); size_t retained=0;
    // threshold 256 means retain none; threshold 1 never promotes zero alpha.
    unsigned best=256;double bestError=std::abs(target);
    for(int t=255;t>=1;--t){retained+=histogram[t];double error=std::abs(double(retained)/before.total-target);
        if(error<bestError-1e-12 || (std::abs(error-bestError)<=1e-12 && std::abs(t-128)<std::abs(int(best)-128))){best=unsigned(t);bestError=error;}}
    for(size_t i=3;i<l.rgba.size();i+=4){unsigned a=l.rgba[i];
        l.rgba[i]=uint8_t(best==256?(a*127u+127u)/255u:std::min(255u,(a*128u+best/2u)/best));}
    auto after=coverage(l);
    if(std::abs(after.fraction()-target)>std::abs(before.fraction()-target)+1e-12)throw std::logic_error("coverage correction regressed");
    return {best,before,after};
}
struct Chain { std::vector<Level> levels; std::vector<Adjustment> diagnostics; size_t logicalBytes{}; };
inline Chain build(const Level& base, size_t budget=96u*1024u*1024u) {
    validate(base); if(base.rgba.size()>budget)throw std::length_error("base mip budget exceeded"); Chain result; auto ref=coverage(base); Level raw=base;
    auto append=[&](Level l,Adjustment stats){if(l.rgba.size()>budget-result.logicalBytes)throw std::length_error("mip budget exceeded");result.logicalBytes+=l.rgba.size();result.levels.push_back(std::move(l));result.diagnostics.push_back(stats);};
    append(base,{128,ref,ref});
    while(raw.width>1||raw.height>1){raw=downsample(raw);Level corrected=raw;auto stats=adjust(corrected,ref.fraction());append(std::move(corrected),stats);}
    return result;
}
} // namespace foliage_mips
