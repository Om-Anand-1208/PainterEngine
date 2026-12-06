#include "scene/Glb.hpp"
#include <iostream>
#include <iomanip>
#include <string_view>
int main(int argc, char** argv) {
    try {
        if (argc != 2 && argc != 3) return 2;
        auto scene = loadGlb(argv[1]);
        if (argc == 3 && std::string_view(argv[2]) == "--json") {
            std::cout << std::setprecision(9) << "{\"meshes\":[";
            for (size_t i = 0; i < scene.meshes.size(); ++i) {
                if (i) std::cout << ',';
                const auto& mesh = scene.meshes.at(i);
                std::cout << "{\"uv\":" << (mesh.hasUV ? "true" : "false") << ",\"bounds\":[";
                for (int k = 0; k < 6; ++k) { if (k) std::cout << ','; std::cout << (k < 3 ? mesh.minimum[k] : mesh.maximum[k-3]); }
                std::cout << "],\"vertices\":[";
                for (size_t j = 0; j < mesh.data.vertices.size(); ++j) {
                    if (j) std::cout << ',';
                    const auto& v = mesh.data.vertices[j];
                    std::cout << '[';
                    const float values[]{v.position.x,v.position.y,v.position.z,v.normal.x,v.normal.y,v.normal.z,
                        v.colour.x,v.colour.y,v.colour.z,v.uv.x,v.uv.y};
                    for (int k = 0; k < 11; ++k) { if (k) std::cout << ','; std::cout << values[k]; }
                    std::cout << ']';
                }
                std::cout << "],\"indices\":[";
                for (size_t j = 0; j < mesh.data.indices.size(); ++j) {
                    if (j) std::cout << ',';
                    std::cout << mesh.data.indices[j];
                }
                std::cout << "]}";
            }
            std::cout << "],\"items\":[";
            for (size_t i = 0; i < scene.items.size(); ++i) {
                if (i) std::cout << ',';
                const auto& item = scene.items[i];
                std::cout << "{\"id\":" << item.mesh << ",\"matrix\":[";
                for (int k = 0; k < 16; ++k) { if (k) std::cout << ','; std::cout << item.object.model[k / 4][k % 4]; }
                std::cout << "],\"tint\":[";
                for (int k = 0; k < 4; ++k) { if (k) std::cout << ','; std::cout << item.object.tint[k]; }
                std::cout << "],\"normalMatrix\":[";
                const auto n = glm::transpose(glm::inverse(glm::mat3(item.object.model)));
                for (int k = 0; k < 9; ++k) { if (k) std::cout << ','; std::cout << n[k / 3][k % 3]; }
                std::cout << "]}";
            }
            std::cout << "]}\n";
            return 0;
        }
        if (argc == 3) {
            auto& v = scene.meshes.at(0).data.vertices.at(0);
            auto& m = scene.items.at(0).object.model;
            std::cout << v.position.x << " " << v.position.y << " " << v.position.z << " "
                      << v.colour.x << " " << v.colour.y << " " << v.colour.z << " "
                      << v.uv.x << " " << v.uv.y << " "
                      << m[3].x << " " << m[3].y << " " << m[3].z << "\n";
            return 0;
        }
        std::cout << scene.meshes.size() << " " << scene.items.size() << "\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
