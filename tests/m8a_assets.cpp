#include "scene/Glb.hpp"
#include <iostream>
#include <stdexcept>
static void require(bool ok) { if(!ok) throw std::runtime_error("M8A source scene preservation mismatch"); }
int main(int argc, char** argv) {
    try {
        if(argc!=3) throw std::runtime_error("expected source and composed assets");
        auto a=loadGlb(argv[1]), b=loadGlb(argv[2]);
        require(b.items.size()==a.items.size()+11 && b.meshes.size()==a.meshes.size()+1);
        for(size_t i=0;i<a.items.size();++i) {
            const auto& x=a.items[i]; const auto& y=b.items[i];
            require(x.mesh==y.mesh && x.material==y.material && x.object.model==y.object.model && x.object.tint==y.object.tint);
            const auto& m=a.meshes.at(x.mesh); const auto& n=b.meshes.at(y.mesh);
            require(m.name==n.name && m.hasUV==n.hasUV && m.minimum==n.minimum && m.maximum==n.maximum && m.data.indices==n.data.indices && m.data.vertices.size()==n.data.vertices.size());
            for(size_t j=0;j<m.data.vertices.size();++j) {
                const auto& u=m.data.vertices[j]; const auto& v=n.data.vertices[j];
                require(u.position==v.position && u.normal==v.normal && u.colour==v.colour && u.uv==v.uv);
            }
        }
        require(b.materials.materialCount()==a.materials.materialCount()+1);
        for(size_t i=0;i<a.materials.materialCount();++i) require(a.materials.material(i)==b.materials.material(i));
        for(size_t i=0;i<a.materials.textureCount();++i) require(a.materials.texture(i)==b.materials.texture(i));
        for(size_t i=0;i<a.materials.imageCount();++i) {
            const auto& x=a.materials.image(i); const auto& y=b.materials.image(i);
            require(x.width==y.width && x.height==y.height && x.rgba==y.rgba);
        }
        require(b.meshes.at(b.items.at(a.items.size()).mesh).name=="terrain");
        std::cout << "PASS: production importer preserves all source nodes, mesh data, images, textures and materials\n";
    } catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
}
