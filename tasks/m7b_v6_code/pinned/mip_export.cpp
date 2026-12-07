// Export the actual pinned CPU chain, not a reimplementation.
#include "render/CoverageMips.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
int main(int argc,char** argv) {
    try {
        if(argc!=5)throw std::invalid_argument("usage: mip_export width height RGBA-file out-directory");
        auto parse=[](const char* s){size_t n;auto x=std::stoul(s,&n);if(n!=std::string(s).size()||x>4096)throw std::invalid_argument("invalid dimension");return uint32_t(x);};
        foliage_mips::Level base{parse(argv[1]),parse(argv[2]),{}};
        base.rgba.resize(foliage_mips::checkedBytes(base.width,base.height));std::ifstream f(argv[3],std::ios::binary|std::ios::ate);
        if(!f || f.tellg()!=std::streamoff(base.rgba.size()))throw std::runtime_error("invalid input length");f.seekg(0);if(!f.read(reinterpret_cast<char*>(base.rgba.data()),std::streamsize(base.rgba.size())))throw std::runtime_error("read failed");
        auto chain=foliage_mips::build(base);auto dest=std::filesystem::path(argv[4]);std::filesystem::create_directories(dest);
        std::cout<<"level,width,height,raw_kept,adjusted_kept,total,threshold\n";
        for(size_t i=0;i<chain.levels.size();++i){const auto& l=chain.levels[i];auto s=chain.diagnostics[i];auto path=dest/(std::to_string(i)+".rgba");
            if(std::filesystem::exists(path))throw std::runtime_error("refusing overwrite");std::ofstream o(path,std::ios::binary);o.write(reinterpret_cast<const char*>(l.rgba.data()),std::streamsize(l.rgba.size()));if(!o)throw std::runtime_error("write failed");std::cout<<i<<","<<l.width<<","<<l.height<<","<<s.before.kept<<","<<s.after.kept<<","<<s.after.total<<","<<s.threshold<<"\n";
        }return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
