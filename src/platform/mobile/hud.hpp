#pragma once
#include "explore.hpp"
namespace painter::explore {
struct HudVertex {float x,y,r,g,b,a;};
struct Hud {
    std::vector<HudVertex> vertices; float aspect;int rotation;
    Hud(float a,int rot=0):aspect(a),rotation(rot){vertices.reserve(1200);}
    HudVertex vertex(V2 p,std::array<float,4> c)const{float x=p.x*2-1,y=p.y*2-1;switch(rotation){case 90:{float t=x;x=-y;y=t;break;}case 180:x=-x;y=-y;break;case 270:{float t=x;x=y;y=-t;break;}}return{x,y,c[0],c[1],c[2],c[3]};}
    void tri(V2 a,V2 b,V2 c,std::array<float,4> col){vertices.push_back(vertex(a,col));vertices.push_back(vertex(b,col));vertices.push_back(vertex(c,col));}
    void rect(float x,float y,float w,float h,std::array<float,4> c){tri({x,y},{x+w,y}, {x+w,y+h},c);tri({x,y},{x+w,y+h},{x,y+h},c);}
    void disk(V2 p,float rad,std::array<float,4> col){for(int i=0;i<32;++i){float a=i*2*pi/32,b=(i+1)*2*pi/32;tri(p,{p.x+std::cos(a)*rad/aspect,p.y+std::sin(a)*rad},{p.x+std::cos(b)*rad/aspect,p.y+std::sin(b)*rad},col);}}
    void text(V2 p,const char* word,float s){
        const auto glyph=[](char c)->const char*{switch(c){case 'A':return "010101111101101";case 'B':return "110101110101110";case 'C':return "111100100100111";case 'D':return "110101101101110";case 'F':return "111100110100100";case 'G':return "111100101101111";case 'H':return "101101111101101";case 'I':return "111010010010111";case 'K':return "101101110101101";case 'L':return "100100100100111";case 'Q':return "111101101111001";case 'V':return "101101101101010";case 'W':return "101101111111101";case 'Y':return "101101010010010";case '%':return "101001010100101";case '-':return "000000111000000";case ':':return "000010000010000";case '/':return "001001010100100";case 'J':return "001001001101111";case 'M':return "101111111101101";case 'P':return "110101110100100";case 'S':return "111100111001111";case 'T':return "111010010010010";case 'R':return "110101110101101";case 'U':return "101101101101111";case 'N':return "101111111111101";case 'E':return "111100110100111";case '0':return "111101101101111";case '.':return "000000000000010";case '4':return "101101111001001";case '5':return "111100111001111";case '6':return "111100111101111";case '7':return "111001010010010";case '8':return "111101111101111";case '9':return "111101111001111";case '1':return "010110010010111";case '2':return "111001111100111";case '3':return "111001111001111";case 'X':return "101101010101101";case 'Z':return "111001010100111";case 'O':return "111101101101111";default:return "000000000000000";}};
        int n=0;while(word[n])++n;float x=p.x-(n*4-1)*s/(2*aspect),y=p.y-2.5f*s;for(int k=0;k<n;++k){auto g=glyph(word[k]);for(int j=0;j<15;++j)if(g[j]=='1')rect(x+(k*4+j%3)*s/aspect,y+j/3*s,s/aspect,s,{1,1,1,.95f});}}
    void build(const Touch& touch,float zoom){vertices.clear();auto l=touch.layout();auto ax=touch.axes();disk(l.stick,l.radius,{.035f,.045f,.06f,.48f});disk(l.stick,l.radius*.88f,{.65f,.72f,.8f,.20f});disk({l.stick.x+ax.x*l.radius*.64f/aspect,l.stick.y-ax.y*l.radius*.64f},l.radius*.29f,{.9f,.95f,1,.65f});for(auto p:{l.reset,l.run,l.jump})disk(p,l.button,{.035f,.045f,.06f,.72f});if(touch.running())disk(l.run,l.button*.88f,{.2f,.55f,.3f,.6f});// Passive indicator only; no zoom hit target.
        int z=std::clamp(int(std::lround(zoom*10)),10,30);char label[]{char('0'+z/10),'.',char('0'+z%10),'X',0};
        rect(.84f,.19f,.12f,.08f,{.035f,.045f,.06f,.55f});text({.90f,.23f},label,.008f);text(l.reset,"RESET",.0075f);text(l.run,"RUN",.010f);text(l.jump,"JUMP",.009f);rect(.5f-.012f/aspect,.5f-.0015f,.024f/aspect,.003f,{1,1,1,.7f});rect(.5f-.0015f/aspect,.5f-.012f,.003f/aspect,.024f,{1,1,1,.7f});}
};
}
