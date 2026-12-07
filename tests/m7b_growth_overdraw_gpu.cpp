#define LIGHT_DIAGNOSTIC
#define GROWTH_DIAGNOSTIC
#include "gpu_readback.cpp"
#include "scene/Camera.hpp"
#include <iomanip>
using Polygon=std::vector<glm::dvec2>;
Polygon clip(const Polygon& in,int axis,double edge,bool keepAbove){
 Polygon out;if(in.empty())return out;auto prev=in.back();bool pin=keepAbove?prev[axis]>=edge:prev[axis]<=edge;
 for(auto cur:in){bool cin=keepAbove?cur[axis]>=edge:cur[axis]<=edge;if(cin!=pin){double t=(edge-prev[axis])/(cur[axis]-prev[axis]);out.push_back(prev+(cur-prev)*t);}if(cin)out.push_back(cur);prev=cur;pin=cin;}return out;
}
double area(const Polygon& p){double s=0;if(p.size()<3)return 0;for(size_t i=0;i<p.size();++i){auto a=p[i],b=p[(i+1)%p.size()];s+=a.x*b.y-a.y*b.x;}return std::abs(s)*.5;}
int main(int argc,char** argv){
 try{if(argc!=2)throw std::runtime_error("expected scene GLB");auto scene=loadGlb(argv[1]);std::vector<DrawItem> leaves;
 for(const auto& item:scene.items)if(scene.materials.material(item.material).alphaMode==AlphaMode::Mask)leaves.push_back({item.mesh,item.object,item.material});
 Camera camera;camera.setView({13.f,7.f,20.f},{0.f,3.f,0.f});auto vp=Camera::projection(float(extent.width)/extent.height)*camera.view();double projected=0;size_t skipped=0;
 for(const auto& item:leaves){const auto& mesh=scene.meshes.at(item.mesh).data;auto matrix=vp*item.object.model;
  for(size_t t=0;t<mesh.indices.size();t+=3){Polygon polygon;bool valid=true;for(size_t k=0;k<3;++k){auto p=matrix*glm::vec4(mesh.vertices[mesh.indices[t+k]].position,1);if(p.w<=0 || p.z<0){valid=false;break;}polygon.push_back({(double(p.x)/p.w+1)*extent.width*.5,(double(p.y)/p.w+1)*extent.height*.5});}if(!valid){++skipped;continue;}
   polygon=clip(polygon,0,0,true);polygon=clip(polygon,0,extent.width,false);polygon=clip(polygon,1,0,true);polygon=clip(polygon,1,extent.height,false);projected+=area(polygon);
  }
 }
 std::atomic_uint warnings{};{Window window(false);Device device;device.initialize(window,warnings);Diagnostic d(device);d.init(false,false,&scene,vp,true,true);auto pixels=d.draw(leaves);size_t covered=0;for(size_t i=0;i<pixels.size();i+=4){float z;std::memcpy(&z,pixels.data()+i,4);covered+=z>.2f && z<1.f;}
 if(!covered)throw std::runtime_error("no foliage coverage");std::cout<<std::setprecision(9)<<"projected clipped card area pixels="<<projected<<" foliage-only visible pixels="<<covered<<" proxy="<<projected/covered<<" skipped near-plane triangles="<<skipped<<"\n";}
 if(warnings)throw std::runtime_error("validation warning");
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
