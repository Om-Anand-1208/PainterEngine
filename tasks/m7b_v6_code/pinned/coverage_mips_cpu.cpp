#include "render/CoverageMips.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <iostream>
#include <cassert>
using namespace foliage_mips;
int main(){
    Level base{16,16,std::vector<uint8_t>(16*16*4)};
    // Sparse fine detail: a single opaque green sample per 2x2 block.
    for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x){size_t i=(y*16+x)*4;bool leaf=x%2==0&&y%2==0;base.rgba[i]=leaf?0:255;base.rgba[i+1]=leaf?180:0;base.rgba[i+2]=0;base.rgba[i+3]=leaf?255:0;}
    auto raw=downsample(base);assert(raw.rgba[0]==0&&raw.rgba[1]==180&&raw.rgba[3]==64); // alpha-weighted linear RGB prevents red fringe
    auto chain=build(base);assert(chain.levels.size()==5);assert(chain.levels[0].rgba==base.rgba);assert(chain.logicalBytes==1364);
    double target=coverage(base).fraction();
    for(size_t i=0;i<chain.levels.size();++i){auto a=chain.diagnostics[i];assert(std::abs(a.after.fraction()-target)<=std::abs(a.before.fraction()-target)+1e-12);std::cout<<i<<","<<a.before.fraction()<<","<<a.after.fraction()<<","<<a.threshold<<"\n";}
    // A nonuniform distribution has a selectable closer threshold.
    Level irregular{4,1,{0,0,0,0,0,0,0,50,0,0,0,100,0,0,0,200}};
    auto st=adjust(irregular,.5);assert(st.before.kept==1&&st.after.kept==2&&irregular.rgba[3]==0);
    // Equality at 128 is preserved, a completely transparent input remains empty.
    Level equality{1,1,{1,2,3,128}};auto eq=build(equality);assert(eq.levels[0].rgba[3]==128);
    Level empty{2,2,std::vector<uint8_t>(16,0)};assert(coverage(build(empty).levels.back()).kept==0);
    Level oneAxis{1,4,std::vector<uint8_t>(16,255)};assert(build(oneAxis).levels.size()==3);
    bool rejected=false;try{(void)build(base,4);}catch(const std::length_error&){rejected=true;}assert(rejected);
    rejected=false;try{(void)build(Level{3,2,std::vector<uint8_t>(24)});}catch(const std::invalid_argument&){rejected=true;}assert(rejected);
    std::cout<<"PASS: deterministic CPU prototype, alpha cutoff, color, bounds, budget, quantization limitations\n";
}
