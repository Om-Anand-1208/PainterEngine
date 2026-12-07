#include "coverage_mips.hpp"
#include <fstream>
#include <iostream>
#include <string>
#include <iterator>
int main(int argc,char** argv){
    try {
        if(argc!=4)throw std::invalid_argument("usage: coverage_probe width height rgba-file");
        auto parse=[](const char* s){size_t n=0;auto v=std::stoul(s,&n);if(n!=std::string(s).size()||v>4096)throw std::invalid_argument("invalid size");return static_cast<uint32_t>(v);};
        foliage_mips::Level base{parse(argv[1]),parse(argv[2]),{}};
        const auto bytes=foliage_mips::checkedBytes(base.width,base.height);
        std::ifstream f(argv[3],std::ios::binary|std::ios::ate);if(!f||f.tellg()!=std::streamoff(bytes))throw std::runtime_error("RGBA length mismatch");
        base.rgba.resize(bytes);f.seekg(0);if(!f.read(reinterpret_cast<char*>(base.rgba.data()),std::streamsize(bytes)))throw std::runtime_error("read failed");
        auto chain=foliage_mips::build(base);
        std::cout<<"level,width,height,ordinary_kept,corrected_kept,total,threshold\n";
        for(size_t i=0;i<chain.levels.size();++i){const auto& l=chain.levels[i];auto s=chain.diagnostics[i];std::cout<<i<<","<<l.width<<","<<l.height<<","<<s.before.kept<<","<<s.after.kept<<","<<s.after.total<<","<<s.threshold<<"\n";}
        std::cout<<"logical_bytes,"<<chain.logicalBytes<<"\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
}
