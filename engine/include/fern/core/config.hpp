#pragma once

// Fern Engine - Configuration System

#include "fern/core/core.hpp"
#include <nlohmann/json.hpp>
#include <unordered_map>
#include <filesystem>

namespace fern {

// =============================================================================
// Configuration Value Types
// =============================================================================

using json = nlohmann::json;

class Config {
public:
    Config() = default;
    explicit Config(std::string_view path);

    Result<void> Load(std::string_view path);
    Result<void> Save(std::string_view path) const;

    // Getters with defaults
    template<typename T>
    T Get(std::string_view key, const T& default_value = T{}) const {
        auto it = values_.find(std::string(key));
        if (it != values_.end()) {
            try { return it->second.get<T>(); }
            catch (...) { return default_value; }
        }
        return default_value;
    }

    // Overload for string literals (const char*) to deduce std::string
    std::string Get(std::string_view key, const char* default_value) const {
        return Get(key, std::string(default_value));
    }

    std::string Get(std::string_view key, std::string_view default_value) const {
        return Get(key, std::string(default_value));
    }

    // Setters
    template<typename T>
    void Set(std::string_view key, const T& value) {
        values_[std::string(key)] = value;
    }

    // Overload for string literals
    void Set(std::string_view key, const char* value) {
        values_[std::string(key)] = std::string(value);
    }

    void Set(std::string_view key, std::string_view value) {
        values_[std::string(key)] = std::string(value);
    }

    // Check if key exists
    bool Has(std::string_view key) const {
        return values_.contains(std::string(key));
    }

    // Remove key
    void Remove(std::string_view key) {
        values_.erase(std::string(key));
    }

    // Get all keys
    std::vector<std::string> Keys() const;

    // Get raw JSON for complex types
    const json& GetRaw(std::string_view key) const;
    json& GetRaw(std::string_view key);

    // Merge another config (for defaults)
    void Merge(const Config& other);

private:
    std::unordered_map<std::string, json> values_;
    std::filesystem::path file_path_;
};

// =============================================================================
// Game Configuration Structure
// =============================================================================

struct GraphicsConfig {
    i32 width = 1920;
    i32 height = 1080;
    bool fullscreen = false;
    bool borderless = false;
    bool vsync = true;
    i32 max_fps = 60;
    i32 msaa_samples = 0;
    std::string quality = "medium"; // low, medium, high
    f32 render_scale = 1.0f;
};

struct AudioConfig {
    f32 master_volume = 1.0f;
    f32 music_volume = 0.8f;
    f32 effects_volume = 1.0f;
    f32 ambience_volume = 0.6f;
    bool mute = false;
};

struct InputConfig {
    bool invert_mouse_y = false;
    f32 mouse_sensitivity = 1.0f;
    bool gamepad_enabled = true;
    f32 gamepad_deadzone = 0.15f;
};

struct GameplayConfig {
    std::string language = "en";
    bool show_tutorial = true;
    bool auto_save = true;
    f32 auto_save_interval = 300.0f; // seconds
    bool show_fps = false;
    bool dev_mode = false;
};

struct GameConfig {
    GraphicsConfig graphics;
    AudioConfig audio;
    InputConfig input;
    GameplayConfig gameplay;

    static GameConfig Default();
    void LoadFrom(const Config& config);
    void SaveTo(Config& config) const;
};

} // namespace fern