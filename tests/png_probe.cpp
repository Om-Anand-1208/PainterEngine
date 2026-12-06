#include "scene/Material.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
int main(int argc,char** argv) {
    if (argc != 2) return 2;
    try {
        std::ifstream f(argv[1],std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(f)),{});
        auto image=decodePng(bytes);
        std::cout << image.width << " " << image.height;
        for (auto v:image.rgba) std::cout << " " << unsigned(v);
        std::cout << '\n';
        return 0;
    } catch(const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
