#include "fern/assets/model_loader.hpp"
#include "fern/core/core.hpp"
#include "fern/render/renderer.hpp"
#include "fern/assets/resource_manager.hpp"
#include <cgltf.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <glm/gtc/type_ptr.hpp>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

namespace fern {

// =============================================================================
// Helper function to convert cgltf_result to string
// =============================================================================

static const char* cgltf_result_to_string(cgltf_result result) {
    switch (result) {
        case cgltf_result_success: return "success";
        case cgltf_result_data_too_short: return "data_too_short";
        case cgltf_result_unknown_format: return "unknown_format";
        case cgltf_result_invalid_json: return "invalid_json";
        case cgltf_result_invalid_gltf: return "invalid_gltf";
        case cgltf_result_invalid_options: return "invalid_options";
        case cgltf_result_file_not_found: return "file_not_found";
        case cgltf_result_io_error: return "io_error";
        case cgltf_result_out_of_memory: return "out_of_memory";
        case cgltf_result_legacy_gltf: return "legacy_gltf";
        default: return "unknown_error";
    }
}

// =============================================================================
// cgltf Callbacks (static member functions)
// =============================================================================

cgltf_result ModelLoader::FileRead(const ::cgltf_memory_options* memory_options, const ::cgltf_file_options* file_options, const char* path, ::cgltf_size* size, void** data) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) return cgltf_result_file_not_found;

    std::streamsize file_size = file.tellg();
    file.seekg(0, std::ios::beg);

    void* buffer = memory_options->alloc_func(memory_options->user_data, static_cast<cgltf_size>(file_size));
    if (!buffer) return cgltf_result_out_of_memory;

    file.read(static_cast<char*>(buffer), file_size);
    *size = static_cast<cgltf_size>(file_size);
    *data = buffer;
    return cgltf_result_success;
}

void ModelLoader::FileRelease(const ::cgltf_memory_options* memory_options, const ::cgltf_file_options* file_options, void* data) {
    memory_options->free_func(memory_options->user_data, data);
}

// =============================================================================
// Model Loading
// =============================================================================

Result<std::shared_ptr<Model>> ModelLoader::LoadModel(std::string_view path, ResourceManager* resource_manager) {
    cgltf_options options = {};
    options.file.read = FileRead;
    options.file.release = FileRelease;
    options.type = cgltf_file_type_invalid; // Auto-detect

    cgltf_data* data = nullptr;
    cgltf_result result = cgltf_parse_file(&options, path.data(), &data);
    if (result != cgltf_result_success) {
        return fern::VoidErrorResult(fern::ErrorCode::ModelLoadFailed,
            std::format("Failed to parse glTF: {} ({})", path, cgltf_result_to_string(result)));
    }

    result = cgltf_load_buffers(&options, data, path.data());
    if (result != cgltf_result_success) {
        cgltf_free(data);
        return fern::VoidErrorResult(fern::ErrorCode::ModelLoadFailed,
            std::format("Failed to load glTF buffers: {}", cgltf_result_to_string(result)));
    }

    cgltf_validate(data);

    auto model = std::make_shared<Model>();
    model->name = std::filesystem::path(path).stem().string();
    model->path = std::string(path);

    std::string base_path = std::filesystem::path(path).parent_path().string();

    // Process all data
    for (cgltf_size i = 0; i < data->meshes_count; ++i) {
        ProcessMesh(&data->meshes[i], *model, data);
    }

    for (cgltf_size i = 0; i < data->materials_count; ++i) {
        ProcessMaterial(&data->materials[i], *model, data);
    }

    for (cgltf_size i = 0; i < data->textures_count; ++i) {
        ProcessTexture(&data->textures[i], *model, data, base_path);
    }

    for (cgltf_size i = 0; i < data->animations_count; ++i) {
        ProcessAnimation(&data->animations[i], *model);
    }

    for (cgltf_size i = 0; i < data->skins_count; ++i) {
        ProcessSkin(&data->skins[i], *model, data);
    }

    // Process scene hierarchy
    if (data->scene) {
        for (cgltf_size i = 0; i < data->scene->nodes_count; ++i) {
            ProcessNode(data->scene->nodes[i], -1, *model, data);
        }
    }

    // Compute world transforms
    ComputeNodeWorldTransforms(*model);

    // Calculate bounds
    CalculateBounds(*model);

    // Load textures if resource manager provided
    if (resource_manager) {
        for (auto& tex : model->textures) {
            if (!tex.loaded && !tex.uri.empty()) {
                std::string tex_path = base_path.empty() ? tex.uri : (base_path + "/" + tex.uri);
                auto tex_handle = resource_manager->Load<TextureResource>(tex_path);
                if (tex_handle) {
                    tex.texture = std::move(tex_handle->GetTexture());
                    tex.loaded = true;
                }
            }
        }
    }

    cgltf_free(data);
    FERN_LOG_INFO("ModelLoader", "Loaded model: {} ({} nodes, {} meshes, {} materials)", model->name, model->nodes.size(), model->meshes.size(), model->materials.size());
    return model;
}

// =============================================================================
// Processing Functions
// =============================================================================

void ModelLoader::ProcessNode(const cgltf_node* node, i32 parent, Model& model, const cgltf_data* data) {
    i32 index = static_cast<i32>(model->nodes.size());

    ModelNode n;
    n.name = node->name ? node->name : ("node_" + std::to_string(index));
    n.parent = parent;

    if (node->has_matrix) {
        n.local_transform = glm::make_mat4(node->matrix);
    } else {
        glm::vec3 translation = node->has_translation ? glm::make_vec3(node->translation) : glm::vec3(0);
        glm::quat rotation = node->has_rotation ? glm::quat(node->rotation[3], node->rotation[0], node->rotation[1], node->rotation[2]) : glm::quat(1, 0, 0, 0);
        glm::vec3 scale = node->has_scale ? glm::make_vec3(node->scale) : glm::vec3(1);
        n.local_transform = glm::translate(glm::mat4(1), translation) *
                           glm::mat4_cast(rotation) *
                           glm::scale(glm::mat4(1), scale);
    }

    if (node->mesh) {
        n.mesh_index = static_cast<i32>(node->mesh - data->meshes);
    }
    if (node->skin) {
        n.skin_index = static_cast<i32>(node->skin - data->skins);
    }

    for (cgltf_size i = 0; i < node->children_count; ++i) {
        n.children.push_back(static_cast<i32>(node->children[i] - data->nodes));
    }

    model->nodes.push_back(std::move(n));

    for (cgltf_size i = 0; i < node->children_count; ++i) {
        ProcessNode(node->children[i], index, *model, data);
    }
}

void ModelLoader::ProcessMesh(const cgltf_mesh* mesh, Model& model, const cgltf_data* data) {
    ModelMesh m;
    m.name = mesh->name ? mesh->name : ("mesh_" + std::to_string(model.meshes.size()));

    u32 vertex_offset = 0;
    u32 index_offset = 0;

    // Collect all vertices and indices
    MeshData mesh_data;

    for (cgltf_size i = 0; i < mesh->primitives_count; ++i) {
        ModelPrimitive prim;
        prim.vertex_offset = vertex_offset;
        prim.index_offset = index_offset;
        prim.material_index = mesh->primitives[i].material ? static_cast<u32>(mesh->primitives[i].material - data->materials) : 0;

        ProcessPrimitive(&mesh->primitives[i], model, data, vertex_offset, index_offset);

        // Update offsets for next primitive
        vertex_offset += prim.index_count > 0 ? 0 : 0; // Will be set in ProcessPrimitive
        index_offset += prim.index_count;
    }

    // Create GPU mesh
    m.mesh_index = static_cast<i32>(model.meshes.size());
    model.meshes.push_back(std::move(m));
}

void ModelLoader::ProcessPrimitive(const cgltf_primitive* prim, Model& model, const cgltf_data* data,
                                   u32& vertex_offset, u32& index_offset) {
    ModelPrimitive mp;
    mp.vertex_offset = vertex_offset;
    mp.index_offset = index_offset;
    mp.material_index = prim->material ? static_cast<u32>(prim->material - data->materials) : 0;
    mp.primitive_type = (prim->type == cgltf_primitive_type_triangles) ? PrimitiveType::Triangles :
                        (prim->type == cgltf_primitive_type_lines) ? PrimitiveType::Lines : PrimitiveType::Points;

    // This is simplified - real implementation would extract all attributes
    // For now, create placeholder
    mp.index_count = 0;
    model.primitives.push_back(mp);

    vertex_offset += prim->indices ? static_cast<u32>(prim->indices->count) : 0;
    index_offset += prim->indices ? static_cast<u32>(prim->indices->count) : 0;
}

template<typename T>
const T* ModelLoader::GetAttribute(const cgltf_primitive* prim, cgltf_attribute_type type,
                                   cgltf_component_type comp_type, usize& out_stride, usize& out_count) {
    for (cgltf_size i = 0; i < prim->attributes_count; ++i) {
        if (prim->attributes[i].type == type && prim->attributes[i].data->component_type == comp_type) {
            const cgltf_accessor* accessor = prim->attributes[i].data;
            out_stride = accessor->stride ? accessor->stride : sizeof(T);
            out_count = static_cast<usize>(accessor->count);
            return static_cast<const T*>(accessor->buffer_view->buffer->data + accessor->offset + accessor->buffer_view->offset);
        }
    }
    return nullptr;
}

void ModelLoader::ProcessMaterial(const cgltf_material* mat, Model& model, const cgltf_data*) {
    ModelMaterial m;
    m.name = mat->name ? mat->name : ("material_" + std::to_string(model.materials.size()));

    if (mat->has_pbr_metallic_roughness) {
        m.base_color = {mat->pbr_metallic_roughness.base_color_factor[0],
                        mat->pbr_metallic_roughness.base_color_factor[1],
                        mat->pbr_metallic_roughness.base_color_factor[2],
                        mat->pbr_metallic_roughness.base_color_factor[3]};
        m.metallic = mat->pbr_metallic_roughness.metallic_factor;
        m.roughness = mat->pbr_metallic_roughness.roughness_factor;

        if (mat->pbr_metallic_roughness.base_color_texture.texture) {
            m.base_color_texture = static_cast<i32>(mat->pbr_metallic_roughness.base_color_texture.texture - data->textures);
        }
        if (mat->pbr_metallic_roughness.metallic_roughness_texture.texture) {
            m.metallic_roughness_texture = static_cast<i32>(mat->pbr_metallic_roughness.metallic_roughness_texture.texture - data->textures);
        }
    }

    if (mat->normal_texture.texture) {
        m.normal_texture = static_cast<i32>(mat->normal_texture.texture - data->textures);
    }
    if (mat->occlusion_texture.texture) {
        m.occlusion_texture = static_cast<i32>(mat->occlusion_texture.texture - data->textures);
    }
    if (mat->emissive_texture.texture) {
        m.emissive_texture = static_cast<i32>(mat->emissive_texture.texture - data->textures);
    }

    m.alpha_cutoff = mat->alpha_cutoff;
    m.double_sided = mat->double_sided;
    m.alpha_blend = mat->alpha_mode == cgltf_alpha_mode_blend;

    model.materials.push_back(std::move(m));
}

void ModelLoader::ProcessTexture(const cgltf_texture* tex, Model& model, const cgltf_data* data, std::string_view base_path) {
    ModelTexture t;
    t.name = tex->name ? tex->name : ("texture_" + std::to_string(model.textures.size()));

    if (tex->image) {
        if (tex->image->uri) {
            t.uri = tex->image->uri;
        }
        // For embedded images (buffer views), we'd need to extract and save
    }

    model.textures.push_back(std::move(t));
}

void ModelLoader::ProcessAnimation(const cgltf_animation* anim, Model& model) {
    ModelAnimation a;
    a.name = anim->name ? anim->name : ("animation_" + std::to_string(model.animations.size()));
    // Simplified - would need to process channels/samplers
    a.duration = 0.0f;
    model.animations.push_back(std::move(a));
}

void ModelLoader::ProcessSkin(const cgltf_skin* skin, Model& model, const cgltf_data* data) {
    ModelSkin s;
    s.name = skin->name ? skin->name : ("skin_" + std::to_string(model.skins.size()));

    if (skin->inverse_bind_matrices) {
        cgltf_size count = skin->inverse_bind_matrices->count;
        const f32* matrices = static_cast<const f32*>(skin->inverse_bind_matrices->buffer_view->buffer->data +
            skin->inverse_bind_matrices->offset + skin->inverse_bind_matrices->buffer_view->offset);
        for (cgltf_size i = 0; i < count; ++i) {
            s.inverse_bind_matrices.push_back(glm::make_mat4(&matrices[i * 16]));
        }
    }

    for (cgltf_size i = 0; i < skin->joints_count; ++i) {
        s.joints.push_back(static_cast<i32>(skin->joints[i] - data->nodes));
    }

    model.skins.push_back(std::move(s));
}

void ModelLoader::CalculateBounds(Model& model) {
    model.bounds_min = {FLT_MAX, FLT_MAX, FLT_MAX};
    model.bounds_max = {-FLT_MAX, -FLT_MAX, -FLT_MAX};

    for (const auto& mesh : model.meshes) {
        // Would need to transform vertices by node world transforms
        // Simplified for now
    }
}

void ModelLoader::ComputeNodeWorldTransforms(Model& model) {
    // Topological sort (parents before children)
    std::vector<i32> order;
    order.reserve(model.nodes.size());

    std::function<void(i32)> visit = [&](i32 idx) {
        const auto& node = model.nodes[idx];
        for (i32 child : node.children) visit(child);
        order.push_back(idx);
    };

    for (i32 i = 0; i < static_cast<i32>(model.nodes.size()); ++i) {
        if (model.nodes[i].parent == -1) visit(i);
    }

    // Compute world transforms
    for (i32 idx : order) {
        auto& node = model.nodes[idx];
        if (node.parent >= 0) {
            node.world_transform = model.nodes[node.parent].world_transform * node.local_transform;
        } else {
            node.world_transform = node.local_transform;
        }
    }
}

// =============================================================================
// Primitive Generators
// =============================================================================

std::shared_ptr<Model> ModelLoader::CreatePlane(f32 width, f32 height, u32 subdivisions) {
    auto model = std::make_shared<Model>();
    model->name = "plane";

    ModelMesh mesh;
    mesh.name = "plane_mesh";

    f32 hw = width * 0.5f;
    f32 hh = height * 0.5f;

    MeshData data;
    f32 step_x = width / subdivisions;
    f32 step_z = height / subdivisions;

    for (u32 z = 0; z <= subdivisions; ++z) {
        for (u32 x = 0; x <= subdivisions; ++x) {
            f32 px = -hw + x * step_x;
            f32 pz = -hh + z * step_z;
            f32 u = static_cast<f32>(x) / subdivisions;
            f32 v = static_cast<f32>(z) / subdivisions;
            data.vertices.push_back({{px, 0, pz}, {0, 1, 0}, {u, v}, {1, 1, 1, 1}});
        }
    }

    for (u32 z = 0; z < subdivisions; ++z) {
        for (u32 x = 0; x < subdivisions; ++x) {
            u32 i0 = z * (subdivisions + 1) + x;
            u32 i1 = i0 + 1;
            u32 i2 = i0 + (subdivisions + 1);
            u32 i3 = i2 + 1;
            data.indices.push_back(i0);
            data.indices.push_back(i2);
            data.indices.push_back(i1);
            data.indices.push_back(i1);
            data.indices.push_back(i2);
            data.indices.push_back(i3);
        }
    }

    mesh.mesh.CreateFromData(data);
    model->meshes.push_back(std::move(mesh));
    model->bounds_min = {-hw, 0, -hh};
    model->bounds_max = {hw, 0, hh};

    return model;
}

std::shared_ptr<Model> ModelLoader::CreateCube(f32 size) {
    auto model = std::make_shared<Model>();
    model->name = "cube";

    ModelMesh mesh;
    mesh.name = "cube_mesh";
    mesh.mesh.CreateCube(size);
    model->meshes.push_back(std::move(mesh));

    model->bounds_min = {-size * 0.5f, -size * 0.5f, -size * 0.5f};
    model->bounds_max = {size * 0.5f, size * 0.5f, size * 0.5f};
    return model;
}

std::shared_ptr<Model> ModelLoader::CreateSphere(f32 radius, u32 rings, u32 sectors) {
    auto model = std::make_shared<Model>();
    model->name = "sphere";

    ModelMesh mesh;
    mesh.name = "sphere_mesh";

    MeshData data;

    for (u32 r = 0; r <= rings; ++r) {
        f32 theta = f32(r) / rings * M_PI;
        f32 sin_theta = sin(theta);
        f32 cos_theta = cos(theta);

        for (u32 s = 0; s <= sectors; ++s) {
            f32 phi = f32(s) / sectors * 2.0f * M_PI;
            f32 sin_phi = sin(phi);
            f32 cos_phi = cos(phi);

            f32 x = cos_phi * sin_theta;
            f32 y = cos_theta;
            f32 z = sin_phi * sin_theta;

            f32 u = f32(s) / sectors;
            f32 v = f32(r) / rings;

            data.vertices.push_back({{x * radius, y * radius, z * radius}, {x, y, z}, {u, v}, {1, 1, 1, 1}});
        }
    }

    for (u32 r = 0; r < rings; ++r) {
        for (u32 s = 0; s < sectors; ++s) {
            u32 i0 = r * (sectors + 1) + s;
            u32 i1 = i0 + 1;
            u32 i2 = i0 + (sectors + 1);
            u32 i3 = i2 + 1;
            data.indices.push_back(i0);
            data.indices.push_back(i2);
            data.indices.push_back(i1);
            data.indices.push_back(i1);
            data.indices.push_back(i2);
            data.indices.push_back(i3);
        }
    }

    mesh.mesh.CreateFromData(data);
    model->meshes.push_back(std::move(mesh));

    model->bounds_min = {-radius, -radius, -radius};
    model->bounds_max = {radius, radius, radius};
    return model;
}

std::shared_ptr<Model> ModelLoader::CreateCylinder(f32 radius, f32 height, u32 segments) {
    auto model = std::make_shared<Model>();
    model->name = "cylinder";

    ModelMesh mesh;
    mesh.name = "cylinder_mesh";

    MeshData data;
    f32 hh = height * 0.5f;

    // Top and bottom centers
    data.vertices.push_back({{0, hh, 0}, {0, 1, 0}, {0.5f, 0.5f}, {1, 1, 1, 1}}); // top center
    u32 top_center = 0;
    data.vertices.push_back({{0, -hh, 0}, {0, -1, 0}, {0.5f, 0.5f}, {1, 1, 1, 1}}); // bottom center
    u32 bottom_center = 1;

    // Ring vertices
    u32 ring_start = 2;
    for (u32 i = 0; i <= segments; ++i) {
        f32 angle = f32(i) / segments * 2.0f * M_PI;
        f32 x = cos(angle) * radius;
        f32 z = sin(angle) * radius;
        f32 u = f32(i) / segments;

        // Top ring
        data.vertices.push_back({{x, hh, z}, {0, 1, 0}, {u, 0}, {1, 1, 1, 1}});
        // Bottom ring
        data.vertices.push_back({{x, -hh, z}, {0, -1, 0}, {u, 1}, {1, 1, 1, 1}});
        // Side
        data.vertices.push_back({{x, hh, z}, {x/radius, 0, z/radius}, {u, 0}, {1, 1, 1, 1}});
        data.vertices.push_back({{x, -hh, z}, {x/radius, 0, z/radius}, {u, 1}, {1, 1, 1, 1}});
    }

    // Top cap
    for (u32 i = 0; i < segments; ++i) {
        data.indices.push_back(top_center);
        data.indices.push_back(ring_start + i * 4 + 4);
        data.indices.push_back(ring_start + i * 4);
    }

    // Bottom cap
    for (u32 i = 0; i < segments; ++i) {
        data.indices.push_back(bottom_center);
        data.indices.push_back(ring_start + i * 4 + 1);
        data.indices.push_back(ring_start + (i + 1) * 4 + 1);
    }

    // Sides
    for (u32 i = 0; i < segments; ++i) {
        u32 i2 = ring_start + i * 4 + 2;
        u32 i3 = ring_start + i * 4 + 3;
        u32 i2n = ring_start + ((i + 1) % segments) * 4 + 2;
        u32 i3n = ring_start + ((i + 1) % segments) * 4 + 3;

        data.indices.push_back(i2);
        data.indices.push_back(i3);
        data.indices.push_back(i2n);
        data.indices.push_back(i2n);
        data.indices.push_back(i3);
        data.indices.push_back(i3n);
    }

    mesh.mesh.CreateFromData(data);
    model->meshes.push_back(std::move(mesh));

    model->bounds_min = {-radius, -hh, -radius};
    model->bounds_max = {radius, hh, radius};
    return model;
}

} // namespace fern