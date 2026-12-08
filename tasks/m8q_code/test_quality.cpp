#include "quality.hpp"
#include "telemetry.hpp"
#include <iostream>
#include <cstdlib>
using namespace painter::quality;
#define CHECK(x) do{if(!(x)){std::cerr<<"failed line "<<__LINE__<<'\n';std::exit(1);}}while(0)
int main(){
 CHECK((scaled({1600,720},65)==Extent{1040,468})); CHECK((scaled({1600,720},80)==Extent{1280,576}));CHECK((scaled({720,1600},100)==Extent{720,1600}));CHECK((scaled({1,1},50)==Extent{1,1}));
 for(auto n:names)CHECK(names.at(unsigned(parse(n)))==n);
 try{parse("bad");return 1;}catch(const std::invalid_argument&){}
 Adaptive a(80);CHECK(!a.observe(0,40,120,30,0,true));CHECK(a.observe(2,40,120,30,0,true)==75);CHECK(!a.observe(3,40,120,30,0,true));CHECK(!a.observe(4,40,120,30,0,true));CHECK(a.observe(12,40,120,30,0,true)==70);
 CHECK(!a.observe(13,60,120,30,3,true));CHECK(!a.observe(14,10,120,30,0,false));
 for(int i=0;i<5;i++){CHECK(!a.observe(25+i*4,20,120,30,0,true));}CHECK(a.observe(46,20,120,30,0,true)==75);
 for(int i=0;i<20;i++){a.observe(50+i*11,50,120,30,0,true);}CHECK(a.scale()==50);
 CHECK(hit(.83,.08,false)==Action::open);CHECK(hit(.20,.36,true)==Action::low);CHECK(hit(.68,.36,true)==Action::ultra);CHECK(apply({},Action::fps60).fps==60);
 auto s=summarize({10,20,30,40},33.333);CHECK(s.median==25&&s.p95==40&&s.overBudget==.25&&s.slow1fps==25);
 CHECK(timestampMs(250,5,8,1000000)==11);CHECK(!timestampMs(0,1,0,1));CHECK(timestampMs(UINT64_MAX,0,64,1000000)==1);
 Window w(2);CHECK(!w.add(10,33.333));CHECK(w.add(20,33.333)->median==15);CHECK(!w.add(30,33.333));w.clear();CHECK(!w.add(10,33.333));
 std::cout<<"quality, extents, adaptive policy, HUD hit zones, telemetry, wraparound: PASS\n";
}
