#include "fern/assets/resource_manager.hpp"
#include "fern/core/core.hpp"
#include "fern/render/renderer.hpp"
#include "fern/audio/audio.hpp"
#include <fstream>

namespace fern {

ResourceManager::~ResourceManager() {
    UnloadAll();
}

std::string ResourceManager::ResolvePath(std::string_view path) const {
    std::filesystem::path p((std::string(path)));
    if (p.is_absolute()) return std::string(path);
    return (asset_root_ / p).string();
}

std::string ResourceManager::NormalizePath(std::string_view path) const {
    std::filesystem::path p((std::string(path)));
    return p.lexically_normal().string();
}

ResourceManager::Stats ResourceManager::GetStats() const {
    Stats stats;
    std::lock_guard lock(mutex_);
    stats.total_resources = resources_.size();
    for (const auto& [_, res] : resources_) {
        if (res->IsLoaded()) stats.loaded_resources++;
    }
    return stats;
}

// =============================================================================
// ShaderResource
// =============================================================================

bool ShaderResource::Load(std::string_view path) {
    path_ = path;
    // Expect path to be a directory with vert.glsl and frag.glsl, or a .json manifest
    std::filesystem::path p = std::filesystem::path(std::string(path));
    std::string vert_path, frag_path;

    if (p.extension() == ".json") {
        // Load from manifest
        std::ifstream file(p);
        if (!file.is_open()) return false;
        nlohmann::json j;
        file >> j;
        vert_path = j.value("vertex", "");
        frag_path = j.value("fragment", "");
        if (vert_path.empty() || frag_path.empty()) return false;
        vert_path = (p.parent_path() / vert_path).string();
        frag_path = (p.parent_path() / frag_path).string();
    } else {
        // Assume directory with vert.glsl and frag.glsl
        vert_path = (p / "vert.glsl").string();
        frag_path = (p / "frag.glsl").string();
        if (!std::filesystem::exists(vert_path) || !std::filesystem::exists(frag_path)) {
            // Try .vert/.frag extensions
            vert_path = (p / "vert.vert").string();
            frag_path = (p / "frag.frag").string();
        }
    }

    auto result = shader_.LoadFromFile(vert_path, frag_path);
    loaded_ = result.has_value();
    return loaded_;
}

// =============================================================================
// TextureResource
// =============================================================================

bool TextureResource::Load(std::string_view path) {
    path_ = path;
    auto result = texture_.LoadFromFile(path, srgb_);
    loaded_ = result.has_value();
    return loaded_;
}

// =============================================================================
// MeshResource
// =============================================================================

bool MeshResource::Load(std::string_view path) {
    path_ = path;
    // For now, create a placeholder - full glTF loading in model_loader
    std::filesystem::path p = std::filesystem::path(std::string(path));
    if (p.extension() == ".gltf" || p.extension() == ".glb") {
        // Will be loaded via ModelLoader
        loaded_ = false; // Placeholder
        return false;
    }
    // Default: create a unit cube
    mesh_.CreateCube(1.0f);
    loaded_ = mesh_.IsValid();
    return loaded_;
}

// =============================================================================
// AudioResource
// =============================================================================

bool AudioResource::Load(std::string_view path) {
    path_ = path;
    // Audio loading requires AudioEngine - this is a placeholder
    // Actual loading done via AudioEngine::LoadSound
    loaded_ = std::filesystem::exists(std::filesystem::path(std::string(path)));
    return loaded_;
}

// =============================================================================
// Convenience Functions
// =============================================================================

ResourceHandle<ShaderResource> LoadShader(ResourceManager& rm, std::string_view name) {
    return rm.Load<ShaderResource>("shaders/" + std::string(name));
}

ResourceHandle<TextureResource> LoadTexture(ResourceManager& rm, std::string_view name, bool srgb) {
    return rm.Load<TextureResource>("textures/" + std::string(name), srgb);
}

ResourceHandle<MeshResource> LoadMesh(ResourceManager& rm, std::string_view name) {
    return rm.Load<MeshResource>("models/" + std::string(name));
}

ResourceHandle<AudioResource> LoadAudio(ResourceManager& rm, std::string_view name) {
    return rm.Load<AudioResource>("audio/" + std::string(name));
}

} // namespace fern