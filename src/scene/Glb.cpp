#include "scene/Glb.hpp"
#include "scene/CheckedLimits.hpp"
#define CGLTF_IMPLEMENTATION
#include "../../third_party/cgltf/cgltf.h"
#include <glm/gtc/type_ptr.hpp>
#include <cmath>
#include <fstream>
#include <functional>
#include <memory>
#include <unordered_map>
#include <cstring>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
constexpr size_t maxInstances = 10000;
constexpr size_t maxExpandedIndices = 30000000;

bool finite(glm::vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z); }
}

ImportedScene loadGlb(const std::filesystem::path& path) {
    try {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        auto length = file.tellg();
        require(length > 0 && length <= 64 * 1024 * 1024, "File missing or exceeds 64 MiB");
        std::vector<char> bytes(static_cast<size_t>(length));
        require(static_cast<bool>(file.seekg(0).read(bytes.data(), length)), "File read failed");
        cgltf_options options{};
        cgltf_data* raw{};
        require(cgltf_parse(&options, bytes.data(), bytes.size(), &raw) == cgltf_result_success, "Invalid GLB");
        std::unique_ptr<cgltf_data, decltype(&cgltf_free)> data(raw, cgltf_free);
        require(data->file_type == cgltf_file_type_glb && data->buffers_count == 1, "Expected a self-contained GLB");
        require(!data->buffers[0].uri && !data->extensions_required_count, "External buffers or required extensions unsupported");
        require(!data->skins_count && !data->animations_count, "Skins and animation unsupported");
        require(data->nodes_count <= 10000, "Node limit exceeded");
        require(cgltf_load_buffers(&options, data.get(), nullptr) == cgltf_result_success, "Invalid embedded buffer");
        for (size_t i = 0; i < data->buffer_views_count; ++i) {
            const auto& view = data->buffer_views[i];
            require(view.buffer == &data->buffers[0] && !view.has_meshopt_compression
                && view.offset <= data->buffers[0].size && view.size <= data->buffers[0].size - view.offset,
                "Invalid or compressed buffer view");
        }
        for (size_t i = 0; i < data->accessors_count; ++i) {
            const auto& a = data->accessors[i];
            require(!a.is_sparse && a.buffer_view && a.count > 0 && a.count <= 3000000,
                "Unsupported or invalid accessor");
            const auto element = cgltf_calc_size(a.type, a.component_type);
            const auto component = cgltf_component_size(a.component_type);
            require(component && a.offset % component == 0 && a.buffer_view->offset % component == 0
                && a.stride % component == 0, "Misaligned accessor");
            require(element && a.stride >= element && a.offset <= a.buffer_view->size
                && element <= a.buffer_view->size - a.offset
                && a.count - 1 <= (a.buffer_view->size - a.offset - element) / a.stride,
                "Accessor exceeds its buffer view");
        }
        require(cgltf_validate(data.get()) == cgltf_result_success, "glTF validation failed");
        require(data->scenes_count > 0, "No scene");
        auto* scene = data->scene ? data->scene : &data->scenes[0];
        ImportedScene out;
        std::unordered_map<const cgltf_primitive*, MeshId> cache;
        std::unordered_map<const cgltf_image*, uint32_t> imageCache;
        std::vector<bool> visited(data->nodes_count);
        size_t verticesTotal = 0, indicesTotal = 0, expandedIndices = 0;
        auto loadPrimitive = [&](const cgltf_primitive& primitive, const char* name) -> MeshId {
            if (auto found = cache.find(&primitive); found != cache.end()) return found->second;
            require(primitive.type == cgltf_primitive_type_triangles && !primitive.targets_count
                && !primitive.has_draco_mesh_compression && !primitive.extensions_count, "Unsupported primitive");
            for (size_t i = 0; i < primitive.attributes_count; ++i) {
                const auto& attr = primitive.attributes[i];
                require(attr.index == 0 && (attr.type == cgltf_attribute_type_position
                    || attr.type == cgltf_attribute_type_normal || attr.type == cgltf_attribute_type_texcoord
                    || attr.type == cgltf_attribute_type_color), "Unsupported vertex attribute");
            }
            for (size_t i = 0; i < primitive.attributes_count; ++i)
                for (size_t j = 0; j < i; ++j)
                    require(primitive.attributes[i].type != primitive.attributes[j].type
                        || primitive.attributes[i].index != primitive.attributes[j].index, "Duplicate vertex attribute");
            auto* pos = cgltf_find_accessor(&primitive, cgltf_attribute_type_position, 0);
            auto* normal = cgltf_find_accessor(&primitive, cgltf_attribute_type_normal, 0);
            auto* uv = cgltf_find_accessor(&primitive, cgltf_attribute_type_texcoord, 0);
            auto* colour = cgltf_find_accessor(&primitive, cgltf_attribute_type_color, 0);
            require(pos && normal, "POSITION and NORMAL required; export normals from Blender");
            require(pos->type == cgltf_type_vec3 && normal->type == cgltf_type_vec3
                && pos->component_type == cgltf_component_type_r_32f
                && normal->component_type == cgltf_component_type_r_32f && !normal->normalized
                && !pos->normalized && normal->count == pos->count,
                "POSITION and NORMAL must be matching float VEC3");
            for (auto* a : {pos, normal, uv, colour, static_cast<const cgltf_accessor*>(primitive.indices)})
                require(!a || (!a->is_sparse && a->buffer_view && a->buffer_view->buffer == &data->buffers[0]
                    && !a->buffer_view->has_meshopt_compression), "Sparse or compressed accessor unsupported");
            require(pos->count > 0 && pos->count <= 1000000 - verticesTotal, "Vertex limit exceeded");
            require(!uv || (uv->type == cgltf_type_vec2 && uv->count == pos->count
                && ((uv->component_type == cgltf_component_type_r_32f && !uv->normalized)
                || (uv->normalized && (uv->component_type == cgltf_component_type_r_8u
                || uv->component_type == cgltf_component_type_r_16u)))), "Invalid UV");
            require(!colour || ((colour->type == cgltf_type_vec3 || colour->type == cgltf_type_vec4)
                && colour->count == pos->count && ((colour->component_type == cgltf_component_type_r_32f && !colour->normalized)
                || (colour->normalized && (colour->component_type == cgltf_component_type_r_8u
                || colour->component_type == cgltf_component_type_r_16u)))), "Invalid colour");
            MeshData mesh;
            mesh.vertices.resize(pos->count);
            for (size_t i = 0; i < pos->count; ++i) {
                auto& v = mesh.vertices[i];
                require(cgltf_accessor_read_float(pos, i, &v.position.x, 3)
                    && cgltf_accessor_read_float(normal, i, &v.normal.x, 3), "Invalid vertex accessor");
                require(finite(v.position) && finite(v.normal), "Invalid vertex");
                require(glm::all(glm::lessThanEqual(glm::abs(v.position), glm::vec3(1e10f))), "Position exceeds range");
                const double normalLength = glm::length(glm::dvec3(v.normal));
                require(std::isfinite(normalLength) && normalLength > 1e-8, "Invalid normal");
                v.normal = glm::vec3(glm::dvec3(v.normal) / normalLength);
                v.colour = glm::vec3(1);
                if (uv) require(cgltf_accessor_read_float(uv, i, &v.uv.x, 2)
                    && std::isfinite(v.uv.x) && std::isfinite(v.uv.y), "Invalid UV value");
                if (colour) {
                    float values[4]{1,1,1,1};
                    require(cgltf_accessor_read_float(colour, i, values, 4), "Invalid colour value");
                    v.colour = {values[0], values[1], values[2]};
                    require(finite(v.colour) && glm::all(glm::greaterThanEqual(v.colour, glm::vec3(0)))
                        && glm::all(glm::lessThanEqual(v.colour, glm::vec3(1)))
                        && std::isfinite(values[3]) && values[3] == 1, "Non-opaque or invalid vertex colour");
                }
            }
            auto count = primitive.indices ? primitive.indices->count : pos->count;
            require(count && count % 3 == 0 && count <= 3000000 - indicesTotal, "Index limit or triangle count invalid");
            if (primitive.indices) require(primitive.indices->type == cgltf_type_scalar
                && (primitive.indices->component_type == cgltf_component_type_r_8u
                || primitive.indices->component_type == cgltf_component_type_r_16u
                || primitive.indices->component_type == cgltf_component_type_r_32u), "Invalid index format");
            for (size_t i = 0; i < count; ++i) {
                auto index = primitive.indices ? cgltf_accessor_read_index(primitive.indices, i) : i;
                require(index < pos->count, "Index out of range");
                mesh.indices.push_back(static_cast<uint32_t>(index));
            }
            for (size_t i = 0; i < count; i += 3) {
                auto a = mesh.vertices[mesh.indices[i]].position, b = mesh.vertices[mesh.indices[i+1]].position;
                auto c = mesh.vertices[mesh.indices[i+2]].position;
                auto cross = glm::cross(glm::dvec3(b)-glm::dvec3(a), glm::dvec3(c)-glm::dvec3(a));
                auto area = glm::length(cross);
                require(std::isfinite(area) && area > 1e-12, "Degenerate or invalid triangle");
            }
            verticesTotal += pos->count;
            indicesTotal += count;
            MeshId id = out.meshes.add(std::move(mesh), name ? name : "glTF mesh", uv != nullptr);
            cache.emplace(&primitive, id);
            return id;
        };
        std::function<void(cgltf_node*, glm::mat4, size_t)> visit;
        visit = [&](cgltf_node* node, glm::mat4 parent, size_t depth) {
            require(depth <= 128 && node >= data->nodes && node < data->nodes + data->nodes_count, "Invalid node hierarchy");
            size_t index = node - data->nodes;
            require(!visited[index], "Cyclic or duplicate node");
            visited[index] = true;
            require(!node->skin && !node->has_mesh_gpu_instancing && !node->weights_count && !node->extensions_count, "Unsupported node");
            if (node->has_rotation) {
                double norm = 0;
                for (float component : node->rotation) norm += double(component) * component;
                require(std::isfinite(norm) && std::abs(norm - 1.0) <= 1e-4, "Invalid rotation quaternion");
            }
            glm::mat4 local;
            cgltf_node_transform_local(node, glm::value_ptr(local));
            glm::mat4 world = parent * local;
            for (int c = 0; c < 4; ++c) for (int r = 0; r < 4; ++r)
                require(std::isfinite(world[c][r]), "Nonfinite transform");
            require(world[0][3] == 0 && world[1][3] == 0 && world[2][3] == 0 && world[3][3] == 1,
                "Non-affine transform unsupported");
            const double determinant = glm::determinant(glm::dmat3(world));
            require(std::isfinite(determinant) && determinant > 1e-9 && determinant < 1e30,
                "Singular, negative or extreme transform unsupported");
            if (node->mesh) for (size_t i = 0; i < node->mesh->primitives_count; ++i) {
                auto& primitive = node->mesh->primitives[i];
                glm::vec4 tint(1);
                TextureId textureId = 0;
                AlphaMode alphaMode = AlphaMode::Opaque;
                float alphaCutoff = .5f;
                bool doubleSided = false;
                if (primitive.material) {
                    require(!primitive.material->normal_texture.texture && !primitive.material->occlusion_texture.texture
                        && !primitive.material->emissive_texture.texture
                        && !primitive.material->pbr_metallic_roughness.metallic_roughness_texture.texture
                        && !primitive.material->extensions_count, "Unsupported material texture or extension");
                    require((primitive.material->alpha_mode == cgltf_alpha_mode_opaque || primitive.material->alpha_mode == cgltf_alpha_mode_mask)
                        , "Unsupported material alpha or double-sided mode");
                    doubleSided=primitive.material->double_sided;
                    if (primitive.material->alpha_mode == cgltf_alpha_mode_mask) { alphaMode = AlphaMode::Mask; alphaCutoff = primitive.material->alpha_cutoff; }
                    require(std::isfinite(alphaCutoff) && alphaCutoff >= 0 && alphaCutoff <= 1, "Invalid alpha cutoff");
                    if (primitive.material->has_pbr_metallic_roughness)
                        tint = glm::make_vec4(primitive.material->pbr_metallic_roughness.base_color_factor);
                    const auto& view = primitive.material->pbr_metallic_roughness.base_color_texture;
                    if (primitive.material->has_pbr_metallic_roughness && view.texture) {
                        require(!view.has_transform && view.texcoord == 0 && !view.texture->has_basisu
                            && !view.texture->has_webp && view.texture->image
                            && !view.texture->image->uri && view.texture->image->buffer_view
                            && view.texture->image->mime_type
                            && std::strcmp(view.texture->image->mime_type, "image/png") == 0,
                            "Base colour requires an embedded PNG and TEXCOORD_0");
                        require(cgltf_find_accessor(&primitive, cgltf_attribute_type_texcoord, 0),
                            "Textured primitive is missing TEXCOORD_0");
                        auto* image = view.texture->image->buffer_view;
                        auto* pixels = cgltf_buffer_view_data(image);
                        require(pixels && image->size <= 64 * 1024 * 1024, "Invalid embedded image");
                        uint32_t imageId;
                        auto foundImage = imageCache.find(view.texture->image);
                        if (foundImage != imageCache.end()) {
                            imageId = foundImage->second;
                        } else {
                            imageId = out.materials.addImage(decodePng({pixels, image->size}));
                            imageCache.emplace(view.texture->image, imageId);
                        }
                        SamplerData sampler;
                        if (auto* source = view.texture->sampler) {
                            sampler.magFilter = source->mag_filter ? source->mag_filter : 9729;
                            sampler.minFilter = source->min_filter ? source->min_filter : 9987;
                            sampler.wrapS = source->wrap_s;
                            sampler.wrapT = source->wrap_t;
                        }
                        auto validWrap = [](int value) { return value == 10497 || value == 33071 || value == 33648; };
                        require((sampler.magFilter == 9728 || sampler.magFilter == 9729)
                            && (sampler.minFilter == 9728 || sampler.minFilter == 9729
                            || (sampler.minFilter >= 9984 && sampler.minFilter <= 9987))
                            && validWrap(sampler.wrapS) && validWrap(sampler.wrapT), "Unsupported sampler");
                        textureId = out.materials.addTexture({imageId, sampler});
                    }
                    require(std::isfinite(tint.x) && std::isfinite(tint.y) && std::isfinite(tint.z)
                        && tint.x >= 0 && tint.x <= 1 && tint.y >= 0 && tint.y <= 1 && tint.z >= 0 && tint.z <= 1 && std::isfinite(tint.w) && tint.w >= 0 && tint.w <= 1 && (alphaMode == AlphaMode::Mask || tint.w == 1),
                        "Invalid or transparent material");
                }
                auto id = loadPrimitive(primitive, node->mesh->name);
                size_t indexCount = out.meshes.at(id).data.indices.size();
                checkedTotal(out.items.size(), 1, maxInstances, "Expanded scene work limit exceeded");
                expandedIndices = checkedTotal(expandedIndices, indexCount, maxExpandedIndices,
                    "Expanded scene work limit exceeded");
                MaterialId material = out.materials.addMaterial({textureId, {tint.x, tint.y, tint.z, tint.w}, alphaMode, alphaCutoff, doubleSided});
                out.items.push_back({id, {world, glm::vec4(tint.x,tint.y,tint.z,1)}, material});
            }
            for (size_t i = 0; i < node->children_count; ++i) visit(node->children[i], world, depth + 1);
        };
        for (size_t i = 0; i < scene->nodes_count; ++i) visit(scene->nodes[i], glm::mat4(1), 0);
        require(!out.items.empty(), "Scene contains no drawable meshes");
        return out;
    } catch (const std::exception& e) {
        throw std::runtime_error(path.string() + ": " + e.what());
    }
}
