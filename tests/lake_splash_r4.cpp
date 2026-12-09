#include "lake_splash_r4.hpp"
#include <stdexcept>
#include <iostream>
using namespace painter::lake_r4;
int main(){Splash s,t;s.emit(1,2,-.02f,1);t.emit(1,2,-.02f,1);if(s.active()!=24||s.particles[0].vy!=t.particles[0].vy)throw std::runtime_error("emission");for(int i=0;i<10;++i)s.emit(1,2,-.02f,1);if(s.active()>48)throw std::runtime_error("capacity");for(int i=0;i<100;++i)s.update(.016f,-.02f);if(s.active()!=0)throw std::runtime_error("expiry");s.emit(0,0,-.02f,.5f);s.clear();if(s.active())throw std::runtime_error("clear");std::cout<<"PASS deterministic emission, bounded capacity, gravity, expiry and clear\n";}
