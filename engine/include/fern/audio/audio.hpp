#pragma once

// Fern Engine - Audio System (miniaudio)

#include "fern/core/core.hpp"
#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <functional>

namespace fern {

// =============================================================================
// Audio Types
// =============================================================================

enum class AudioBus : u8 {
    Master = 0,
    Music,
    Effects,
    Ambience,
    UI,
    Count
};

struct SoundConfig {
    f32 volume = 1.0f;
    f32 pitch = 1.0f;
    f32 pan = 0.0f;          // -1.0 (left) to 1.0 (right)
    bool loop = false;
    bool spatial = false;    // 3D positional audio
    f32 min_distance = 1.0f;
    f32 max_distance = 50.0f;
    AudioBus bus = AudioBus::Effects;
};

struct AudioListener {
    glm::vec3 position = {0, 0, 0};
    glm::vec3 velocity = {0, 0, 0};
    glm::vec3 forward = {0, 0, -1};
    glm::vec3 up = {0, 1, 0};
};

// =============================================================================
// Sound Handle
// =============================================================================

class Sound {
public:
    Sound() = default;
    ~Sound();

    Sound(const Sound&) = delete;
    Sound& operator=(const Sound&) = delete;
    Sound(Sound&& other) noexcept;
    Sound& operator=(Sound&& other) noexcept;

    bool IsValid() const { return handle_ != nullptr; }

    void Play(const SoundConfig& config = {});
    void Stop();
    void Pause();
    void Resume();

    void SetVolume(f32 volume);
    void SetPitch(f32 pitch);
    void SetPan(f32 pan);
    void SetPosition(const glm::vec3& pos);
    void SetVelocity(const glm::vec3& vel);
    void SetLoop(bool loop);

    bool IsPlaying() const;
    f32 GetVolume() const;
    f32 GetPitch() const;

private:
    friend class AudioEngine;
    struct Impl;
    Impl* handle_ = nullptr;
    void* engine_ = nullptr;
};

// =============================================================================
// Audio Engine
// =============================================================================

class AudioEngine {
public:
    AudioEngine();
    ~AudioEngine();

    Result<void> Initialize();
    void Shutdown();

    // Update (call once per frame)
    void Update();

    // Load sound from file
    Result<Sound> LoadSound(std::string_view path);

    // Play one-shot sound
    void PlaySound(std::string_view path, const SoundConfig& config = {});

    // Music
    void PlayMusic(std::string_view path, bool loop = true, f32 fade_time = 1.0f);
    void StopMusic(f32 fade_time = 1.0f);
    void PauseMusic();
    void ResumeMusic();

    // Ambience
    void PlayAmbience(std::string_view path, bool loop = true, f32 fade_time = 2.0f);
    void StopAmbience(f32 fade_time = 2.0f);

    // Bus volumes
    void SetBusVolume(AudioBus bus, f32 volume);
    f32 GetBusVolume(AudioBus bus) const;
    void SetMasterVolume(f32 volume) { SetBusVolume(AudioBus::Master, volume); }

    // Listener
    void SetListener(const AudioListener& listener);
    const AudioListener& GetListener() const { return listener_; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    AudioListener listener_;
    f32 bus_volumes_[static_cast<usize>(AudioBus::Count)] = {1.0f, 0.8f, 1.0f, 0.6f, 1.0f};
};

} // namespace fern