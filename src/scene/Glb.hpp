#pragma once
#include "scene/MeshRegistry.hpp"
#include "scene/Material.hpp"
#include <filesystem>

struct ImportedItem {
    MeshId mesh;
    ObjectData object;
    MaterialId material{};
};

struct ImportedScene {
    MeshRegistry meshes;
    Materials materials;
    std::vector<ImportedItem> items;
};

ImportedScene loadGlb(const std::filesystem::path& path);
