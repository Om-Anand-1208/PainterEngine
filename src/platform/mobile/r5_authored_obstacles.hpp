#pragma once
#include "r5_art_obstacles.hpp"
namespace painter::explore {
inline std::vector<Box> jungleR5AuthoredObstacles(){auto b=jungleR5ArtObstacles();
b.push_back({{-3.7456061f,0.4095917f,9.5486687f},{-2.6762690f,1.0300473f,10.6451966f}});
b.push_back({{2.9315173f,0.4454713f,9.7876968f},{3.6831944f,1.5905068f,10.2577132f}});
return b;}
}
