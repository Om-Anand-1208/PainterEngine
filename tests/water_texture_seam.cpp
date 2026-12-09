#include <png.h>
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <vector>
int main(int argc,char**argv){
 try{
  if(argc!=4)throw std::runtime_error("Expected three water PNG files");
  for(int i=1;i<argc;++i){
   png_image im{};im.version=PNG_IMAGE_VERSION;
   if(!png_image_begin_read_from_file(&im,argv[i]))throw std::runtime_error("PNG header decode failed");
   im.format=PNG_FORMAT_RGBA;
   if(im.width!=1024||im.height!=1024){png_image_free(&im);throw std::runtime_error("Wrong texture dimensions");}
   std::vector<uint8_t> pixels(PNG_IMAGE_SIZE(im));
   if(!png_image_finish_read(&im,nullptr,pixels.data(),0,nullptr)){png_image_free(&im);throw std::runtime_error("PNG decode failed");}
   unsigned gap=0;
   for(unsigned n=0;n<1024;++n)for(unsigned c=0;c<4;++c){
    gap=std::max(gap,unsigned(std::abs(int(pixels[(n*1024)*4+c])-int(pixels[(n*1024+1023)*4+c]))));
    gap=std::max(gap,unsigned(std::abs(int(pixels[n*4+c])-int(pixels[(1023*1024+n)*4+c]))));
   }
   png_image_free(&im);if(gap>1)throw std::runtime_error("Opposing edges differ by more than one level");
   std::cout<<"PASS option "<<i<<" PNG decode 1024x1024, max edge delta "<<gap<<"\n";
  }
  return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
