#include "effects.hpp"
#include <iostream>
#include <limits>
using namespace m8b;
void req(bool a){if(!a)throw std::runtime_error("effect test");}
int main(){
for(int i=0;i<3;++i)req(ambient[i]+direct[i]<=1.f);req(fresnel(1)==.04f&&fresnel(0)==1.f);req(fresnel(.3f)>fresnel(.8f));
for(float x:{-4.f,0.f,2.f})for(float z:{-2.f,0.f,5.f})req(std::abs(ripple(x,z,0)-ripple(x,z,tau))<.00002f);
req(advance(tau,.05f)<.01f);req(advance(1,10)==advance(1,.05f));req(validated({1,.5f,1,0}).water==1);bool caught=false;try{validated({0,0,2,0});}catch(...){caught=true;}req(caught);caught=false;try{advance(0,std::numeric_limits<float>::quiet_NaN());}catch(...){caught=true;}req(caught);std::cout<<"PASS std140 effects, bounded phase, periodic ripples, Fresnel, palette and validation\n";
}
