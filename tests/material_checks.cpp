#include "scene/Glb.hpp"
#include <fstream>
#include <limits>
#include <iostream>
#include <iterator>
#include <stdexcept>

void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }

int main(int argc, char** argv) {
    try {
        require(argc == 3, "Expected GLB and PNG paths");
        std::ifstream file(argv[2], std::ios::binary);
        std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(file)), {});
        failNextPngAllocation();
        try { decodePng(bytes); throw std::logic_error("PNG allocation failure not injected"); }
        catch (const std::bad_alloc&) {}
        auto image = decodePng(bytes);
        require(image.width == 64 && image.height == 64, "PNG dimensions");
        require(image.rgba[0] == 240 && image.rgba[1] == 50 && image.rgba[2] == 40 && image.rgba[3] == 255, "Top-left pixel");
        for (uint32_t y = 0; y < 64; ++y) for (uint32_t x = 0; x < 64; ++x) {
            const std::array<std::array<uint8_t,3>,4> quadrants{{{240,50,40},{45,205,80},{35,95,235},{245,210,55}}};
            auto expected = quadrants[(y >= 32 ? 2 : 0) + (x >= 32 ? 1 : 0)];
            if (x >= 4 && x < 12 && y >= 4 && y < 20) expected = {255,255,255};
            if (x >= 48 && x < 60 && y >= 53 && y < 60) expected = {20,20,20};
            size_t i = (y * 64 + x) * 4;
            require(image.rgba[i] == expected[0] && image.rgba[i+1] == expected[1]
                && image.rgba[i+2] == expected[2] && image.rgba[i+3] == 255, "UV chart pixel mismatch");
        }
        auto offset = (63*64+63)*4;
        require(image.rgba[offset] == 245 && image.rgba[offset+1] == 210 && image.rgba[offset+2] == 55, "Bottom-right pixel");
        auto scene = loadGlb(argv[1]);
        require(scene.materials.imageCount() == 2 && scene.materials.textureCount() == 2
            && scene.materials.materialCount() == 2 && scene.items.size() == 19, "Material counts");
        for (const auto& item : scene.items) require(item.material == scene.items[0].material, "Material reuse");
        const auto texture = scene.materials.material(scene.items[0].material).texture;
        const auto& sampler = scene.materials.texture(texture).sampler;
        require(sampler.magFilter == 9728 && sampler.minFilter == 9728 && sampler.wrapS == 10497, "Sampler decode");
        require(scene.materials.addImage(image) == 1, "Image deduplication");
        require(scene.materials.addTexture(scene.materials.texture(texture)) == texture, "Texture deduplication");
        MaterialData mask{texture,{1,1,1,1},AlphaMode::Mask,.5f};
        auto maskId=scene.materials.addMaterial(mask);
        require(scene.materials.addMaterial(mask)==maskId && maskId!=scene.items[0].material, "MASK material identity");
        auto half=mask;half.factor[3]=.5f;require(scene.materials.addMaterial(half)!=maskId,"MASK factor identity");
        auto doubleMask=mask;doubleMask.doubleSided=true;require(scene.materials.addMaterial(doubleMask)!=maskId,"Double-sided material identity");
        auto cutoff=mask;cutoff.alphaCutoff=.7f;require(scene.materials.addMaterial(cutoff)!=maskId,"MASK cutoff identity");
        for (float bad : {-1.f,1.1f,std::numeric_limits<float>::quiet_NaN()}) {
            auto invalid=mask;invalid.alphaCutoff=bad;bool rejected=false;
            try { scene.materials.addMaterial(invalid); } catch(const std::invalid_argument&) { rejected=true; }
            require(rejected,"Invalid cutoff accepted");
            invalid=mask;invalid.factor[3]=bad;rejected=false;
            try { scene.materials.addMaterial(invalid); } catch(const std::invalid_argument&) { rejected=true; }
            require(rejected,"Invalid alpha factor accepted");
        }
        auto distinct = scene.materials.texture(texture);
        distinct.sampler.wrapS = 33071;
        require(scene.materials.addTexture(distinct) != texture && scene.materials.imageCount() == 2, "Distinct sampler");
        bytes.resize(30);
        try { decodePng(bytes); throw std::logic_error("Truncated PNG accepted"); }
        catch (const std::runtime_error&) {}
        try { scene.materials.texture(999); throw std::logic_error("Invalid texture ID accepted"); }
        catch (const std::out_of_range&) {}
        try { scene.materials.image(999); throw std::logic_error("Invalid image ID accepted"); }
        catch (const std::out_of_range&) {}
        try { scene.materials.material(999); throw std::logic_error("Invalid material ID accepted"); }
        catch (const std::out_of_range&) {}
        try { scene.materials.addMaterial({999,{1,1,1,1}}); throw std::logic_error("Invalid material texture accepted"); }
        catch (const std::out_of_range&) {}
        Materials rollback;
        auto oldBytes = rollback.diagnosticBytes();
        rollback.failNextImageInsertion();
        try { rollback.addImage(image); throw std::logic_error("Insertion failure not injected"); }
        catch (const std::bad_alloc&) {}
        require(rollback.imageCount() == 1 && rollback.diagnosticBytes() == oldBytes, "Image budget rollback");
        require(rollback.addImage(image) == 1, "Image insertion recovery");
        Materials budget;
        ImageData large{2048,2048,std::vector<uint8_t>(2048 * 2048 * 4)};
        bool rejected = false;
        for (unsigned i = 0; i < 8; ++i) {
            large.rgba[0] = static_cast<uint8_t>(i);
            try { budget.addImage(large); }
            catch (const std::runtime_error&) { rejected = true; break; }
        }
        require(rejected && budget.imageCount() == 7, "Aggregate mip budget");
        std::cout << "PNG, pixels, sampler, material and aggregate budget checks passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
