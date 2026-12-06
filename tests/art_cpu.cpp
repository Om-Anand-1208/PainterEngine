#include "scene/Art.hpp"
#include <iostream>
#include <limits>
static uint32_t hash3(uint32_t x,uint32_t y,uint32_t z,uint32_t seed) {
    uint32_t h=x*0x8da6b343u ^ y*0xd8163841u ^ z*0xcb1ab31fu ^ seed*0x9e3779b9u;
    h ^= h>>16; h *= 0x7feb352du; h ^= h>>15; h *= 0x846ca68bu; return h^(h>>16);
}
int main() {
    try {
        ArtProfile p; validateArt(p);
        for(auto type:{ArtPreset::Neutral,ArtPreset::Stone,ArtPreset::Foliage,ArtPreset::Wood}) validateArt(makeArtPreset(type,17));
        if(makeArtPreset(ArtPreset::Neutral).scales.x!=0 || makeArtPreset(ArtPreset::Wood).style.y<=1) throw std::runtime_error("Preset identity or aspect");
        bool invalid=false; try { (void)makeArtPreset(static_cast<ArtPreset>(99)); } catch(const std::invalid_argument&) { invalid=true; }
        if(!invalid) throw std::runtime_error("Invalid art preset accepted");
        auto h=hash3(uint32_t(-1),2,3,17);
        if (h!=0x4a3cc7a2u || h==hash3(uint32_t(-1),2,3,18)) throw std::runtime_error("Hash determinism");
        for(int i=0;i<7;++i) {
            ArtProfile bad;
            if(i==0) bad.scales.x=-.01f;
            if(i==1) bad.scales.y=0;
            if(i==2) bad.scales.z=65;
            if(i==3) bad.scales.w=std::numeric_limits<float>::quiet_NaN();
            if(i==4) bad.style.x=4;
            if(i==5) bad.style.y=0;
            if(i==6) bad.style.z=65536;
            bool rejected=false; try {validateArt(bad);} catch(const std::invalid_argument&) { rejected=true; }
            if(!rejected) throw std::runtime_error("Invalid profile accepted");
        }
        std::cout << "Art parameter bounds and neutral default passed\n";
        return 0;
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
