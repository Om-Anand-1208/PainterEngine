#pragma once
#include "quality.hpp"
#include <array>
#include <cstdio>
namespace painter::quality {
template<class H> void menu(H& h,Settings s,bool tierActive,bool capActive,unsigned actualScale,double renderMs,double gpuMs,double displayHz,const char* notice=nullptr){
 h.vertices.clear();using C=std::array<float,4>;const C panel{.025f,.035f,.045f,.94f},normal{.14f,.18f,.23f,.95f},selected{.16f,.42f,.35f,.98f};
 h.rect(.13f,.10f,.74f,.80f,panel);h.text({.50f,.18f},"QUALITY",.014f);h.rect(.77f,.13f,.07f,.10f,normal);h.text({.805f,.18f},"X",.012f);
 const char* labels[]={"LOW","MED","HIGH","ULTRA"};for(unsigned i=0;i<4;++i){float l=.18f+i*.16f;h.rect(l,.32f,.14f,.13f,tierActive && i==unsigned(s.tier)?selected:normal);h.text({l+.07f,.385f},labels[i],.009f);}
 h.rect(.18f,.52f,.17f,.12f,capActive && s.fps==30?selected:normal);h.text({.265f,.58f},"30 FPS",.009f);h.rect(.37f,.52f,.17f,.12f,capActive && s.fps==60?selected:normal);h.text({.455f,.58f},"60 FPS",.009f);
 h.rect(.18f,.72f,.25f,.12f,s.overlay?selected:normal);h.text({.305f,.78f},"STATS",.009f);
 h.rect(.46f,.72f,.30f,.12f,normal);h.text({.61f,.78f},"AUTO N/A",.009f);
 char line[128];std::snprintf(line,sizeof line,"SCALE %u%%",actualScale);h.text({.5f,.26f},line,.007f);
 char g[24],r[24],d[24];if(gpuMs>=0)std::snprintf(g,sizeof g,"%.1f",gpuMs);else std::snprintf(g,sizeof g,"N/A");
 if(renderMs>=0)std::snprintf(r,sizeof r,"%.1f",renderMs);else std::snprintf(r,sizeof r,"N/A");
 if(displayHz>=0)std::snprintf(d,sizeof d,"%.1f",displayHz);else std::snprintf(d,sizeof d,"N/A");
 std::snprintf(line,sizeof line,"GPU %s MS RENDER %s MS DISPLAY %s HZ",g,r,d);h.text({.5f,.685f},line,.006f);
 if(notice && *notice)h.text({.5f,.875f},notice,.006f);
}
template<class H> void overlay(H& h,unsigned scale,unsigned cap,double renderMs,double gpuMs,double displayHz){
 using C=std::array<float,4>;h.rect(.015f,.035f,.34f,.105f,C{.025f,.035f,.045f,.72f});
 char g[24],r[24],d[24],line[128];if(gpuMs>=0)std::snprintf(g,sizeof g,"%.1f",gpuMs);else std::snprintf(g,sizeof g,"N/A");
 if(renderMs>=0)std::snprintf(r,sizeof r,"%.1f",renderMs);else std::snprintf(r,sizeof r,"N/A");
 if(displayHz>=0)std::snprintf(d,sizeof d,"%.1f",displayHz);else std::snprintf(d,sizeof d,"N/A");
 std::snprintf(line,sizeof line,"SCALE %u%% CAP %u",scale,cap);h.text({.185f,.065f},line,.0055f);
 std::snprintf(line,sizeof line,"GPU %s MS RENDER %s MS",g,r);h.text({.185f,.095f},line,.0055f);
 std::snprintf(line,sizeof line,"DISPLAY %s HZ",d);h.text({.185f,.125f},line,.0055f);
}
}
