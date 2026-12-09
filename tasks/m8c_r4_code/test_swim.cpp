#include "lake_swim_r4.hpp"
#include <iostream>
#include <stdexcept>
#include <limits>
using namespace painter::lake_r4;
void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
int main(){State s;auto tick=[&](float bed,bool dive=false,bool up=false){s.update(1,2,bed,bed+1.65f,.016f,dive,up);};
 tick(.5f);check(!s.swimming&&std::abs(s.eye-2.15f)<.001f,"land");
 s.update(1,2,.5f,3.0f,.016f,false,false);check(s.eye==3.0f,"dry jump camera");
 tick(-.5f);check(!s.swimming,"wade");tick(-1.1f);check(s.swimming&&s.age==0,"enter");
 tick(-.87f);check(s.swimming&&s.age>0,"hysteresis");
 tick(-2.82f,true);for(int i=0;i<250;++i)tick(-2.82f);check(s.underwater&&s.diving&&s.eye> -2.57f,"dive");
 tick(-.85f);for(int i=0;i<100;++i)tick(-.85f);check(s.eye>=-.60f,"bed clamp");
 tick(-2.82f,false,true);for(int i=0;i<250;++i)tick(-2.82f);check(!s.diving&&!s.underwater&&std::abs(s.eye-.53f)<.01f,"surface");
 tick(-.72f);check(!s.swimming,"exit");tick(-.82f);check(!s.swimming,"no chatter");
 s.update(0,0,0,1.65f,.016f,false,false,true);check(!s.swimming&&!s.underwater&&s.age==10,"reset");
 s.update(0,0,0,1.65f,std::numeric_limits<float>::quiet_NaN(),true,false);check(!s.swimming,"invalid dt");
 std::cout<<"PASS dry jump, wading, hysteresis, dive, floor clamp, surface, exit, reset, invalid dt\n";
}
