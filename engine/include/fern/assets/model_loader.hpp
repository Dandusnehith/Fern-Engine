#pragma once

// Fern Engine - glTF Model Loader (cgltf)

#include "fern/core/core.hpp"
#include "fern/render/renderer.hpp"
#include <cgltf.h>
#include <vector>
#include <string>
#include <memory>

// Forward declaration
class ResourceManager;

namespace fern {

// =============================================================================
// Model Data Structures
// =============================================================================

struct ModelNode {
    std::string name;
    glm::mat4 local_transform = glm::mat4(1.0f);
    glm::mat4 world_transform = glm::mat4(1.0f);
    i32 parent = -1;
    std::vector<i32> children;
    i32 mesh_index = -1;
    i32 skin_index = -1;
};

struct ModelMesh {
    std::string name;
    Mesh mesh;
    std::vector<u32> primitive_indices; // Indices into model's primitive list
    u32 material_index = 0;
};

struct ModelPrimitive {
    u32 vertex_offset = 0;
    u32 index_offset = 0;
    u32 index_count = 0;
    u32 material_index = 0;
    PrimitiveType primitive_type = PrimitiveType::Triangles;
};

struct ModelMaterial {
    std::string name;
    glm::vec4 base_color = {1, 1, 1, 1};
    f32 metallic = 0.0f;
    f32 roughness = 1.0f;
    f32 alpha_cutoff = 0.5f;
    bool double_sided = false;
    bool alpha_blend = false;

    // Texture indices (into model's texture list)
    i32 base_color_texture = -1;
    i32 normal_texture = -1;
    i32 metallic_roughness_texture = -1;
    i32 occlusion_texture = -1;
    i32 emissive_texture = -1;
};

struct ModelTexture {
    std::string name;
    std::string uri; // Path relative to model
    Texture texture;
    bool loaded = false;
};

struct ModelAnimation {
    std::string name;
    f32 duration = 0.0f;
    // Simplified - full animation support would be more complex
};

struct ModelSkin {
    std::string name;
    std::vector<glm::mat4> inverse_bind_matrices;
    std::vector<i32> joints; // Node indices
};

struct Model {
    std::string name;
    std::string path;

    std::vector<ModelNode> nodes;
    std::vector<ModelMesh> meshes;
    std::vector<ModelPrimitive> primitives;
    std::vector<ModelMaterial> materials;
    std::vector<ModelTexture> textures;
    std::vector<ModelAnimation> animations;
    std::vector<ModelSkin> skins;

    // Bounds
    glm::vec3 bounds_min = {0, 0, 0};
    glm::vec3 bounds_max = {0, 0, 0};
};

// =============================================================================
// Model Loader
// =============================================================================

class ModelLoader {
public:
    ModelLoader() = default;

    // Load glTF model from file
    Result<std::shared_ptr<Model>> LoadModel(std::string_view path, ResourceManager* resource_manager = nullptr);

    // Create model from simple geometry
    static std::shared_ptr<Model> CreatePlane(f32 width, f32 height, u32 subdivisions = 1);
    static std::shared_ptr<Model> CreateCube(f32 size);
    static std::shared_ptr<Model> CreateSphere(f32 radius, u32 rings = 16, u32 sectors = 32);
    static std::shared_ptr<Model> CreateCylinder(f32 radius, f32 height, u32 segments = 16);

private:
    // cgltf callbacks (using global namespace cgltf types)
    static cgltf_result FileRead(const ::cgltf_memory_options* memory_options, const ::cgltf_file_options* file_options, const char* path, ::cgltf_size* size, void** data);
    static void FileRelease(const ::cgltf_memory_options* memory_options, const ::cgltf_file_options* file_options, void* data);

    // Processing
    void ProcessNode(const cgltf_node* node, i32 parent, Model& model, const cgltf_data* data);
    void ProcessMesh(const cgltf_mesh* mesh, Model& model, const cgltf_data* data);
    void ProcessPrimitive(const cgltf_primitive* prim, Model& model, const cgltf_data* data, u32& mesh_vertex_offset, u32& mesh_index_offset);
    void ProcessMaterial(const cgltf_material* mat, Model& model, const cgltf_data* data);
    void ProcessTexture(const cgltf_texture* tex, Model& model, const cgltf_data* data, std::string_view base_path);
    void ProcessAnimation(const cgltf_animation* anim, Model& model);
    void ProcessSkin(const cgltf_skin* skin, Model& model, const cgltf_data* data);

    // Attribute access
    template<typename T>
    const T* GetAttribute(const cgltf_primitive* prim, cgltf_attribute_type type, cgltf_component_type comp_type, usize& out_stride, usize& out_count);

    void CalculateBounds(Model& model);
    void ComputeNodeWorldTransforms(Model& model);
};

} // namespace fern