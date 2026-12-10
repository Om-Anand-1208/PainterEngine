#include "platform/mobile/water_interaction.hpp"
#include "scene/Lighting.hpp"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace painter::water;
void require(bool b,const char* m){if(!b)throw std::runtime_error(m);}
int main(){try{
 Interaction gentle,heavy;
 auto a=gentle.update(.016f,1,2,.1f,-.1f,-.4f,1.f,0.f,false,false);
 auto b=heavy.update(.016f,1,2,.1f,-.1f,-.4f,1.f,3.f,false,false);
 require(a.event==Event::impact && b.event==Event::impact && b.strength>a.strength,"impact magnitude");
 require(gentle.ripples()[0].x==1 && gentle.ripples()[0].z==2,"impact location");
 require(gentle.update(.016f,1,2,-.1f,-.1f,-.4f,0,0,false,false).event==Event::none,"duplicate impact");
 for(int i=0;i<20;++i)gentle.update(.05f,1,2,-.1f,-.1f,-.4f,0,0,false,false);
 auto w=gentle.update(.016f,2,2,-.1f,-.1f,-.4f,1.f,0,false,false);
 require(w.event==Event::wade && w.strength<a.strength,"wading");
 for(int i=0;i<20;++i)gentle.update(.05f,1,2,-1,-1,-2,0,0,true,false);
 auto sw=gentle.update(.016f,2,2,-1,-1,-2,1.f,0,true,false);
 require(sw.event==Event::stroke,"surface swim stroke");
 for(int i=0;i<20;++i)gentle.update(.05f,1,2,-1,-1,-2,0,0,true,false);
 require(gentle.update(.016f,2,2,-1,-1,-2,1,0,true,true).event==Event::none,"underwater stroke");
 require(gentle.update(std::numeric_limits<float>::quiet_NaN(),0,0,1,0,-1,0,0,false,false).event==Event::none,"nonfinite input");
 gentle.update(0,0,0,0,0,0,0,0,false,false,true);
 for(auto ring:gentle.ripples())require(ring.strength==0,"reset");
 require(sizeof(FrameUniform)==416 && offsetof(FrameUniform,lakeWind)==336 && offsetof(FrameUniform,lakeRipples)==352,"uniform layout");
 std::cout<<"PASS impact strength/location, wading, swimming, underwater suppression, reset and uniform offsets; impact "<<a.strength<<" -> "<<b.strength<<"\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
