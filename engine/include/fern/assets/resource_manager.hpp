#pragma once

// Fern Engine - Resource Manager

#include "fern/core/core.hpp"
#include "fern/render/renderer.hpp"
#include "fern/audio/audio.hpp"
#include <nlohmann/json.hpp>
#include <unordered_map>
#include <memory>
#include <mutex>
#include <filesystem>

namespace fern {

// =============================================================================
// Resource Base
// =============================================================================

class Resource {
public:
    virtual ~Resource() = default;
    virtual bool Load(std::string_view path) = 0;
    virtual void Unload() = 0;
    bool IsLoaded() const { return loaded_; }

protected:
    bool loaded_ = false;
    std::string path_;
};

// =============================================================================
// Resource Handle
// =============================================================================

template<typename T>
class ResourceHandle {
public:
    ResourceHandle() = default;
    ResourceHandle(std::shared_ptr<T> ptr) : ptr_(std::move(ptr)) {}

    T* Get() const { return ptr_.get(); }
    T* operator->() const { return ptr_.get(); }
    T& operator*() const { return *ptr_; }
    explicit operator bool() const { return ptr_ != nullptr; }

    bool IsValid() const { return ptr_ && ptr_->IsLoaded(); }

private:
    std::shared_ptr<T> ptr_;
};

// =============================================================================
// Resource Manager
// =============================================================================

class ResourceManager {
public:
    ResourceManager() = default;
    ~ResourceManager();

    // Set base asset path
    void SetAssetRoot(std::string_view path) { asset_root_ = path; }
    const std::filesystem::path& GetAssetRoot() const { return asset_root_; }

    // Load resource (returns handle, loads if not cached)
    template<typename T, typename... Args>
    ResourceHandle<T> Load(std::string_view path, Args&&... args) {
        std::string full_path = ResolvePath(path);
        std::string key = NormalizePath(full_path);

        std::lock_guard lock(mutex_);
        auto it = resources_.find(key);
        if (it != resources_.end()) {
            auto typed = std::dynamic_pointer_cast<T>(it->second);
            if (typed) return ResourceHandle<T>(typed);
        }

        // Create and load
        auto resource = std::make_shared<T>(std::forward<Args>(args)...);
        if (!resource->Load(full_path)) {
            FERN_LOG_ERROR("Resources", "Failed to load resource: {}", full_path);
            return ResourceHandle<T>();
        }

        resources_[key] = resource;
        FERN_LOG_DEBUG("Resources", "Loaded: {}", full_path);
        return ResourceHandle<T>(resource);
    }

    // Get existing resource
    template<typename T>
    ResourceHandle<T> Get(std::string_view path) {
        std::string key = NormalizePath(ResolvePath(path));
        std::lock_guard lock(mutex_);
        auto it = resources_.find(key);
        if (it != resources_.end()) {
            return ResourceHandle<T>(std::dynamic_pointer_cast<T>(it->second));
        }
        return ResourceHandle<T>();
    }

    // Unload specific resource
    void Unload(std::string_view path) {
        std::string key = NormalizePath(ResolvePath(path));
        std::lock_guard lock(mutex_);
        auto it = resources_.find(key);
        if (it != resources_.end()) {
            it->second->Unload();
            resources_.erase(it);
        }
    }

    // Unload all
    void UnloadAll() {
        std::lock_guard lock(mutex_);
        for (auto& [_, res] : resources_) {
            res->Unload();
        }
        resources_.clear();
    }

    // Reload all (for hot-reload)
    void ReloadAll() {
        std::lock_guard lock(mutex_);
        for (auto& [key, res] : resources_) {
            res->Unload();
            if (!res->Load(key)) {
                FERN_LOG_WARN("Resources", "Failed to reload: {}", key.c_str());
            }
        }
    }

    // Get stats
    struct Stats {
        usize total_resources = 0;
        usize loaded_resources = 0;
        usize memory_estimate = 0;
    };
    Stats GetStats() const;

private:
    std::string ResolvePath(std::string_view path) const;
    std::string NormalizePath(std::string_view path) const;

    std::filesystem::path asset_root_ = "content";
    std::unordered_map<std::string, std::shared_ptr<Resource>> resources_;
    mutable std::mutex mutex_;
};

// =============================================================================
// Specialized Resource Types
// =============================================================================

class ShaderResource : public Resource {
public:
    ShaderResource() = default;
    bool Load(std::string_view path) override;
    void Unload() override { if (shader_.IsValid()) shader_ = Shader(); }
    Shader& GetShader() { return shader_; }

private:
    Shader shader_;
};

class TextureResource : public Resource {
public:
    TextureResource(bool srgb = false) : srgb_(srgb) {}
    bool Load(std::string_view path) override;
    void Unload() override { if (texture_.IsValid()) texture_ = Texture(); }
    Texture& GetTexture() { return texture_; }

private:
    Texture texture_;
    bool srgb_ = false;
};

class MeshResource : public Resource {
public:
    MeshResource() = default;
    bool Load(std::string_view path) override;
    void Unload() override { if (mesh_.IsValid()) mesh_ = Mesh(); }
    Mesh& GetMesh() { return mesh_; }

private:
    Mesh mesh_;
};

class AudioResource : public Resource {
public:
    AudioResource() = default;
    bool Load(std::string_view path) override;
    void Unload() override { if (sound_.IsValid()) sound_ = Sound(); }
    Sound& GetSound() { return sound_; }

private:
    Sound sound_;
};

// =============================================================================
// Convenience Functions
// =============================================================================

ResourceHandle<ShaderResource> LoadShader(ResourceManager& rm, std::string_view name);
ResourceHandle<TextureResource> LoadTexture(ResourceManager& rm, std::string_view name, bool srgb = false);
ResourceHandle<MeshResource> LoadMesh(ResourceManager& rm, std::string_view name);
ResourceHandle<AudioResource> LoadAudio(ResourceManager& rm, std::string_view name);

} // namespace fern