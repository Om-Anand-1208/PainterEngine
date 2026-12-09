#include "lake_swim.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace painter::explore;
void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
int main(){try{
 LakeSwim water;water.update({0,0,8},.016f,false,false);check(!water.swimming(),"land incorrectly swimming");
 water.update({0,0,6},.016f,false,false);check(water.swimming()&&!water.underwater()&&water.splashAge()<.1f,"entry failed");
 water.update({0,0,0},.016f,true,false);for(int i=0;i<200;i++)water.update({0,0,0},.016f,false,false);check(water.diving()&&water.underwater()&&water.eyeY()>LakeSwim::bedHeight({0,0,0}),"dive or bed clamp failed");
 water.update({0,0,0},.016f,false,true);for(int i=0;i<200;i++)water.update({0,0,0},.016f,false,false);check(!water.diving()&&!water.underwater(),"surface request failed");
 water.update({0,0,8},.016f,false,false);check(!water.swimming(),"shore exit failed");
 water.update({0,0,0},.016f,false,false);water.update({0,0,0},.016f,true,false,true);check(!water.swimming()&&!water.diving(),"reset failed");
 std::cout<<"PASS lake entry, bounded dive, buoyancy, surface, exit and reset\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
