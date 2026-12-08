#pragma once
#include "quality.hpp"
#include <array>
#include <cstdio>
namespace painter::quality {
// H is existing painter::explore::Hud. Extend its bitmap glyph table for all
// letters below; original HUD only includes a subset. Draw menu instead of gameplay HUD.
template<class H> void menu(H& h,Settings s,unsigned actualScale,double intervalHz,double gpuMs){
 h.vertices.clear();using C=std::array<float,4>;const C panel{.025f,.035f,.045f,.94f},normal{.14f,.18f,.23f,.95f},selected{.16f,.42f,.35f,.98f};
 h.rect(.13f,.10f,.74f,.80f,panel);h.text({.50f,.18f},"QUALITY",.014f);h.rect(.77f,.13f,.07f,.10f,normal);h.text({.805f,.18f},"X",.012f);
 const char* labels[]={"LOW","MED","HIGH","ULTRA"};for(unsigned i=0;i<4;++i){float l=.18f+i*.16f;h.rect(l,.32f,.14f,.13f,i==unsigned(s.tier)?selected:normal);h.text({l+.07f,.385f},labels[i],.009f);}
 h.rect(.18f,.52f,.17f,.12f,s.fps==30?selected:normal);h.text({.265f,.58f},"30 FPS",.009f);h.rect(.37f,.52f,.17f,.12f,s.fps==60?selected:normal);h.text({.455f,.58f},"60 FPS",.009f);
 h.rect(.18f,.72f,.25f,.12f,s.overlay?selected:normal);h.text({.305f,.78f},"STATS",.009f);h.rect(.46f,.72f,.30f,.12f,s.automatic?selected:normal);h.text({.61f,.78f},"AUTO",.009f);
 char b[64];std::snprintf(b,sizeof b,"%u%% %.1f HZ %.1f MS",actualScale,intervalHz,gpuMs);h.text({.5f,.26f},b,.007f);
}
}
