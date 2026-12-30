#include "fern/core/config.hpp"
#include "fern/core/core.hpp"
#include <fstream>

namespace fern {

Config::Config(std::string_view path) {
    Load(path);
}

Result<void> Config::Load(std::string_view path) {
    file_path_ = path;

    if (!std::filesystem::exists(file_path_)) {
        FERN_LOG_INFO("Config", "Config file not found: {}, using defaults", path);
        return {};
    }

    std::ifstream file(file_path_);
    if (!file.is_open()) {
        return fern::VoidErrorResult(fern::ErrorCode::FileNotFound, "Failed to open config file: " + std::string(path));
    }

    try {
        json root;
        file >> root;

        for (auto& [key, value] : root.items()) {
            values_[key] = std::move(value);
        }

        FERN_LOG_INFO("Config", "Loaded config from: {}", path);
        return {};
    }
    catch (const std::exception& e) {
        return fern::VoidErrorResult(fern::ErrorCode::InvalidFormat, std::format("Failed to parse config: {}", e.what()));
    }
}

Result<void> Config::Save(std::string_view path) const {
    std::filesystem::path target = path.empty() ? file_path_ : path;

    if (target.empty()) {
        return fern::VoidErrorResult(fern::ErrorCode::InvalidArgument, "No config file path specified");
    }

    // Ensure directory exists
    if (target.has_parent_path()) {
        std::filesystem::create_directories(target.parent_path());
    }

    // Atomic write via temp file
    std::filesystem::path temp = target;
    temp += ".tmp";

    try {
        json root;
        for (auto& [key, value] : values_) {
            root[key] = value;
        }

        std::ofstream file(temp);
        if (!file.is_open()) {
            return fern::VoidErrorResult(fern::ErrorCode::SaveFailed, "Failed to open temp file for writing");
        }

        file << std::setw(4) << root << std::endl;
        file.close();

        std::filesystem::rename(temp, target);
        FERN_LOG_INFO("Config", "Saved config to: {}", target.string().c_str());
        return {};
    }
    catch (const std::exception& e) {
        std::filesystem::remove(temp);
        return fern::VoidErrorResult(fern::ErrorCode::SaveFailed, std::format("Failed to save config: {}", e.what()));
    }
}

std::vector<std::string> Config::Keys() const {
    std::vector<std::string> keys;
    keys.reserve(values_.size());
    for (const auto& [key, _] : values_) {
        keys.push_back(key);
    }
    return keys;
}

const json& Config::GetRaw(std::string_view key) const {
    static const json empty;
    auto it = values_.find(std::string(key));
    return it != values_.end() ? it->second : empty;
}

json& Config::GetRaw(std::string_view key) {
    return values_[std::string(key)];
}

void Config::Merge(const Config& other) {
    for (const auto& [key, value] : other.values_) {
        if (!values_.contains(key)) {
            values_[key] = value;
        }
    }
}

// =============================================================================
// GameConfig Implementation
// =============================================================================

GameConfig GameConfig::Default() {
    return GameConfig{};
}

void GameConfig::LoadFrom(const Config& config) {
    // Graphics
    graphics.width = config.Get("graphics.width", 1920);
    graphics.height = config.Get("graphics.height", 1080);
    graphics.fullscreen = config.Get("graphics.fullscreen", false);
    graphics.borderless = config.Get("graphics.borderless", false);
    graphics.vsync = config.Get("graphics.vsync", true);
    graphics.max_fps = config.Get("graphics.max_fps", 60);
    graphics.msaa_samples = config.Get("graphics.msaa_samples", 0);
    graphics.quality = config.Get("graphics.quality", "medium");
    graphics.render_scale = config.Get("graphics.render_scale", 1.0f);

    // Audio
    audio.master_volume = config.Get("audio.master_volume", 1.0f);
    audio.music_volume = config.Get("audio.music_volume", 0.8f);
    audio.effects_volume = config.Get("audio.effects_volume", 1.0f);
    audio.ambience_volume = config.Get("audio.ambience_volume", 0.6f);
    audio.mute = config.Get("audio.mute", false);

    // Input
    input.invert_mouse_y = config.Get("input.invert_mouse_y", false);
    input.mouse_sensitivity = config.Get("input.mouse_sensitivity", 1.0f);
    input.gamepad_enabled = config.Get("input.gamepad_enabled", true);
    input.gamepad_deadzone = config.Get("input.gamepad_deadzone", 0.15f);

    // Gameplay
    gameplay.language = config.Get("gameplay.language", "en");
    gameplay.show_tutorial = config.Get("gameplay.show_tutorial", true);
    gameplay.auto_save = config.Get("gameplay.auto_save", true);
    gameplay.auto_save_interval = config.Get("gameplay.auto_save_interval", 300.0f);
    gameplay.show_fps = config.Get("gameplay.show_fps", false);
    gameplay.dev_mode = config.Get("gameplay.dev_mode", false);
}

void GameConfig::SaveTo(Config& config) const {
    // Graphics
    config.Set("graphics.width", graphics.width);
    config.Set("graphics.height", graphics.height);
    config.Set("graphics.fullscreen", graphics.fullscreen);
    config.Set("graphics.borderless", graphics.borderless);
    config.Set("graphics.vsync", graphics.vsync);
    config.Set("graphics.max_fps", graphics.max_fps);
    config.Set("graphics.msaa_samples", graphics.msaa_samples);
    config.Set("graphics.quality", graphics.quality);
    config.Set("graphics.render_scale", graphics.render_scale);

    // Audio
    config.Set("audio.master_volume", audio.master_volume);
    config.Set("audio.music_volume", audio.music_volume);
    config.Set("audio.effects_volume", audio.effects_volume);
    config.Set("audio.ambience_volume", audio.ambience_volume);
    config.Set("audio.mute", audio.mute);

    // Input
    config.Set("input.invert_mouse_y", input.invert_mouse_y);
    config.Set("input.mouse_sensitivity", input.mouse_sensitivity);
    config.Set("input.gamepad_enabled", input.gamepad_enabled);
    config.Set("input.gamepad_deadzone", input.gamepad_deadzone);

    // Gameplay
    config.Set("gameplay.language", gameplay.language);
    config.Set("gameplay.show_tutorial", gameplay.show_tutorial);
    config.Set("gameplay.auto_save", gameplay.auto_save);
    config.Set("gameplay.auto_save_interval", gameplay.auto_save_interval);
    config.Set("gameplay.show_fps", gameplay.show_fps);
    config.Set("gameplay.dev_mode", gameplay.dev_mode);
}

} // namespace fern