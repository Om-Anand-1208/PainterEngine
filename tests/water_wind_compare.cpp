#include <png.h>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>
struct Image {unsigned width,height;std::vector<uint8_t> data;};
Image load(const char* path){png_image im{};im.version=PNG_IMAGE_VERSION;if(!png_image_begin_read_from_file(&im,path))throw std::runtime_error("PNG read");im.format=PNG_FORMAT_RGBA;Image out{im.width,im.height,std::vector<uint8_t>(PNG_IMAGE_SIZE(im))};if(!png_image_finish_read(&im,nullptr,out.data.data(),0,nullptr)){png_image_free(&im);throw std::runtime_error("PNG decode");}png_image_free(&im);return out;}
int main(int argc,char**argv){try{
 if(argc!=3)throw std::runtime_error("Expected calm and windy screenshots");auto a=load(argv[1]),b=load(argv[2]);if(a.width!=1600||a.height!=600||a.width!=b.width||a.height!=b.height)throw std::runtime_error("Screenshot dimensions");
 uint64_t changed=0,sum=0,count=0;for(unsigned y=345;y<590;++y)for(unsigned x=350;x<900;++x){auto i=(y*a.width+x)*4;int delta=0;for(int c=0;c<3;++c)delta+=std::abs(int(a.data[i+c])-int(b.data[i+c]));if(delta>6)++changed;sum+=delta;count+=3;}
 if(changed<1000)throw std::runtime_error("No substantial water-region change");
 std::cout<<"PASS calm versus windy: "<<changed<<" changed pixels; mean RGB absolute delta="<<double(sum)/count<<" levels in fixed water region\n";return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
