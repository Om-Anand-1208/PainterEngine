#include "scene/Glb.hpp"
#include "scene/CheckedLimits.hpp"
#include <climits>
#include "scene/MeshPacking.hpp"
#include <iostream>
#include <stdexcept>

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

int main(int argc, char** argv) {
    try {
        require(argc == 2, "Expected fixture path");
        require(checkedTotal(INT32_MAX-1,1,INT32_MAX,"limit") == INT32_MAX, "signed boundary");
        require(checkedTotal(UINT32_MAX-1,1,UINT32_MAX,"limit") == UINT32_MAX, "unsigned boundary");
        require(checkedTotal(29,1,30,"limit") == 30, "cumulative boundary");
        for (auto limit : {size_t(INT32_MAX), size_t(UINT32_MAX), size_t(30)}) {
            try { checkedTotal(limit,1,limit,"limit"); throw std::logic_error("Overflow accepted"); }
            catch (const std::overflow_error&) {}
        }
        auto scene = loadGlb(argv[1]);
        require(scene.meshes.size() == 1 && scene.items.size() == 19, "Incorrect mesh reuse");
        const auto& mesh = scene.meshes.at(0);
        require(mesh.data.vertices.size() == 24 && mesh.data.indices.size() == 36 && mesh.hasUV, "Incorrect fixture geometry");
        require(mesh.minimum == glm::vec3(-.5f) && mesh.maximum == glm::vec3(.5f), "Incorrect local bounds");
        for (const auto& item : scene.items) require(item.mesh == 0, "Instance did not share mesh");
        require(glm::vec3(scene.items.front().object.model[3]) == glm::vec3(-1.5f, .23f, 0), "Incorrect node transform");
        MeshRegistry registry;
        registry.add(makeMesh(Shape::Cube), "cube");
        registry.add(makeMesh(Shape::Sphere), "sphere");
        auto packed = packMeshes(registry);
        require(packed.ranges.size() == 2 && packed.ranges[0].firstIndex == 0
            && packed.ranges[1].firstIndex == 36 && packed.ranges[1].baseVertex == 24,
            "Incorrect packed draw ranges");
        try { scene.meshes.at(1); throw std::runtime_error("Invalid mesh ID accepted"); }
        catch (const std::out_of_range&) {}
        try { loadGlb("this-file-does-not-exist.glb"); throw std::runtime_error("Missing file accepted"); }
        catch (const std::runtime_error& e) { require(std::string(e.what()).find("File missing") != std::string::npos, "Missing file diagnostic"); }
        std::cout << "GLB fixture and registry checks passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
