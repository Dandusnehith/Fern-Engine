#include "fern/audio/audio.hpp"
#include "fern/core/core.hpp"
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>
#include <unordered_map>
#include <string>
#include <mutex>

namespace fern {

// =============================================================================
// Internal Implementation
// =============================================================================

struct AudioEngine::Impl {
    ma_engine engine;
    ma_engine_config config;

    // Sound cache
    std::unordered_map<std::string, ma_sound> sounds;
    std::mutex sounds_mutex;

    // Music/ambience handles
    ma_sound music_handle;
    ma_sound ambience_handle;
    bool has_music = false;
    bool has_ambience = false;

    Impl() {
        memset(&music_handle, 0, sizeof(ma_sound));
        memset(&ambience_handle, 0, sizeof(ma_sound));
    }
};

struct Sound::Impl {
    ma_sound sound;
    bool owned = false; // If true, we own the sound and should uninit it
};

AudioEngine::AudioEngine() : impl_(std::make_unique<Impl>()) {}

AudioEngine::~AudioEngine() {
    Shutdown();
}

Result<void> AudioEngine::Initialize() {
    impl_->config = ma_engine_config_init();
    impl_->config.noAutoStart = MA_FALSE;

    ma_result result = ma_engine_init(&impl_->config, &impl_->engine);
    if (result != MA_SUCCESS) {
        FERN_RETURN_ERROR(AudioLoadFailed, std::format("Failed to initialize miniaudio: {}", ma_result_description(result)));
    }

    // Start the engine
    ma_engine_start(&impl_->engine);

    FERN_LOG_INFO("Audio", "Audio engine initialized");
    return {};
}

void AudioEngine::Shutdown() {
    if (!impl_) return;

    // Stop all sounds
    std::lock_guard lock(impl_->sounds_mutex);
    for (auto& [_, sound] : impl_->sounds) {
        ma_sound_stop(&sound);
        ma_sound_uninit(&sound);
    }
    impl_->sounds.clear();

    if (impl_->has_music) {
        ma_sound_stop(&impl_->music_handle);
        ma_sound_uninit(&impl_->music_handle);
        impl_->has_music = false;
    }
    if (impl_->has_ambience) {
        ma_sound_stop(&impl_->ambience_handle);
        ma_sound_uninit(&impl_->ambience_handle);
        impl_->has_ambience = false;
    }

    ma_engine_stop(&impl_->engine);
    ma_engine_uninit(&impl_->engine);

    FERN_LOG_INFO("Audio", "Audio engine shutdown");
}

void AudioEngine::Update() {
    if (!impl_) return;

    // Update listener - miniaudio uses ma_engine_set_listener_position (available in newer versions)
    // For now, we skip listener updates as the API may vary
    // In miniaudio, listener is typically handled via engine node position

    // Apply bus volumes (miniaudio doesn't have buses, so we track them manually)
    // In a full implementation, you'd use ma_engine_node_set_volume for each bus
}

Result<Sound> AudioEngine::LoadSound(std::string_view path) {
    Sound sound;
    sound.handle_ = new Sound::Impl();
    sound.engine_ = this;

    std::string path_str(path);
    ma_sound* snd = &static_cast<Sound::Impl*>(sound.handle_)->sound;

    std::lock_guard lock(impl_->sounds_mutex);
    auto it = impl_->sounds.find(path_str);
    if (it != impl_->sounds.end()) {
        // Copy the sound (miniaudio doesn't support easy cloning, so we load again)
        // For now, just return a new instance
    }

    // MA_SOUND_FLAG_DECODE means decode entire file into memory (good for sound effects)
    ma_result result = ma_sound_init_from_file(&impl_->engine, path.data(), MA_SOUND_FLAG_DECODE, nullptr, nullptr, snd);
    if (result != MA_SUCCESS) {
        delete static_cast<Sound::Impl*>(sound.handle_);
        sound.handle_ = nullptr;
        FERN_RETURN_ERROR(AudioLoadFailed, std::format("Failed to load sound {}: {}", path, ma_result_description(result)));
    }

    static_cast<Sound::Impl*>(sound.handle_)->owned = true;
    impl_->sounds[path_str] = *snd; // Cache for reference

    return Result<Sound>(std::move(sound));
}

void AudioEngine::PlaySound(std::string_view path, const SoundConfig& config) {
    auto sound_result = LoadSound(path);
    if (!sound_result) {
        FERN_LOG_WARN("Audio", "Failed to load sound for playback: {}", path);
        return;
    }
    sound_result.value().Play(config);
}

void AudioEngine::PlayMusic(std::string_view path, bool loop, f32 fade_time) {
    (void)fade_time; // Not implemented yet
    StopMusic(0.0f);

    ma_uint32 flags = MA_SOUND_FLAG_STREAM;
    if (loop) flags |= MA_SOUND_FLAG_LOOPING;

    ma_result result = ma_sound_init_from_file(&impl_->engine, path.data(), flags, nullptr, nullptr, &impl_->music_handle);

    if (result != MA_SUCCESS) {
        FERN_LOG_ERROR("Audio", "Failed to load music {}: {}", path, ma_result_description(result));
        return;
    }

    impl_->has_music = true;
    ma_sound_set_volume(&impl_->music_handle, bus_volumes_[static_cast<usize>(AudioBus::Music)] * bus_volumes_[static_cast<usize>(AudioBus::Master)]);
    ma_sound_start(&impl_->music_handle);
}

void AudioEngine::StopMusic(f32 fade_time) {
    (void)fade_time; // Not implemented yet
    if (impl_->has_music) {
        ma_sound_stop(&impl_->music_handle);
        ma_sound_uninit(&impl_->music_handle);
        impl_->has_music = false;
    }
}

void AudioEngine::PauseMusic() {
    if (impl_->has_music) ma_sound_stop(&impl_->music_handle);
}

void AudioEngine::ResumeMusic() {
    if (impl_->has_music) ma_sound_start(&impl_->music_handle);
}

void AudioEngine::PlayAmbience(std::string_view path, bool loop, f32 fade_time) {
    (void)fade_time; // Not implemented yet
    StopAmbience(0.0f);

    ma_uint32 flags = MA_SOUND_FLAG_STREAM;
    if (loop) flags |= MA_SOUND_FLAG_LOOPING;

    ma_result result = ma_sound_init_from_file(&impl_->engine, path.data(), flags, nullptr, nullptr, &impl_->ambience_handle);

    if (result != MA_SUCCESS) {
        FERN_LOG_ERROR("Audio", "Failed to load ambience {}: {}", path, ma_result_description(result));
        return;
    }

    impl_->has_ambience = true;
    ma_sound_set_volume(&impl_->ambience_handle, bus_volumes_[static_cast<usize>(AudioBus::Ambience)] * bus_volumes_[static_cast<usize>(AudioBus::Master)]);
    ma_sound_start(&impl_->ambience_handle);
}

void AudioEngine::StopAmbience(f32 fade_time) {
    (void)fade_time; // Not implemented yet
    if (impl_->has_ambience) {
        ma_sound_stop(&impl_->ambience_handle);
        ma_sound_uninit(&impl_->ambience_handle);
        impl_->has_ambience = false;
    }
}

void AudioEngine::SetBusVolume(AudioBus bus, f32 volume) {
    usize idx = static_cast<usize>(bus);
    bus_volumes_[idx] = Clamp(volume, 0.0f, 1.0f);

    // Apply to active sounds
    if (bus == AudioBus::Music && impl_->has_music) {
        ma_sound_set_volume(&impl_->music_handle, bus_volumes_[static_cast<usize>(AudioBus::Music)] * bus_volumes_[static_cast<usize>(AudioBus::Master)]);
    }
    if (bus == AudioBus::Ambience && impl_->has_ambience) {
        ma_sound_set_volume(&impl_->ambience_handle, bus_volumes_[static_cast<usize>(AudioBus::Ambience)] * bus_volumes_[static_cast<usize>(AudioBus::Master)]);
    }
}

f32 AudioEngine::GetBusVolume(AudioBus bus) const {
    return bus_volumes_[static_cast<usize>(bus)];
}

void AudioEngine::SetListener(const AudioListener& listener) {
    listener_ = listener;
}

// =============================================================================
// Sound Implementation
// =============================================================================

Sound::~Sound() {
    if (handle_) {
        auto* impl = static_cast<Impl*>(handle_);
        if (impl->owned) {
            ma_sound_stop(&impl->sound);
            ma_sound_uninit(&impl->sound);
        }
        delete impl;
        handle_ = nullptr;
    }
}

Sound::Sound(Sound&& other) noexcept : handle_(other.handle_), engine_(other.engine_) {
    other.handle_ = nullptr;
    other.engine_ = nullptr;
}

Sound& Sound::operator=(Sound&& other) noexcept {
    if (this != &other) {
        this->~Sound();
        handle_ = other.handle_;
        engine_ = other.engine_;
        other.handle_ = nullptr;
        other.engine_ = nullptr;
    }
    return *this;
}

void Sound::Play(const SoundConfig& config) {
    if (!handle_) return;
    auto* impl = static_cast<Impl*>(handle_);

    // ma_sound_set_volume takes (sound*, volume) - 2 arguments
    ma_sound_set_volume(&impl->sound, config.volume * engine_->bus_volumes_[static_cast<usize>(config.bus)] * engine_->bus_volumes_[static_cast<usize>(AudioBus::Master)]);
    ma_sound_set_pitch(&impl->sound, config.pitch);
    ma_sound_set_pan(&impl->sound, config.pan);
    ma_sound_set_looping(&impl->sound, config.loop);

    if (config.spatial) {
        // miniaudio spatial audio setup would go here
    }

    ma_sound_start(&impl->sound);
}

void Sound::Stop() {
    if (!handle_) return;
    ma_sound_stop(&static_cast<Impl*>(handle_)->sound);
}

void Sound::Pause() {
    if (!handle_) return;
    ma_sound_stop(&static_cast<Impl*>(handle_)->sound);
}

void Sound::Resume() {
    if (!handle_) return;
    ma_sound_start(&static_cast<Impl*>(handle_)->sound);
}

void Sound::SetVolume(f32 volume) {
    if (!handle_) return;
    ma_sound_set_volume(&static_cast<Impl*>(handle_)->sound, volume);
}

void Sound::SetPitch(f32 pitch) {
    if (!handle_) return;
    ma_sound_set_pitch(&static_cast<Impl*>(handle_)->sound, pitch);
}

void Sound::SetPan(f32 pan) {
    if (!handle_) return;
    ma_sound_set_pan(&static_cast<Impl*>(handle_)->sound, pan);
}

void Sound::SetPosition(const glm::vec3& pos) {
    if (!handle_) return;
    ma_sound_set_position(&static_cast<Impl*>(handle_)->sound, pos.x, pos.y, pos.z);
}

void Sound::SetVelocity(const glm::vec3& vel) {
    if (!handle_) return;
    ma_sound_set_velocity(&static_cast<Impl*>(handle_)->sound, vel.x, vel.y, vel.z);
}

void Sound::SetLoop(bool loop) {
    if (!handle_) return;
    ma_sound_set_looping(&static_cast<Impl*>(handle_)->sound, loop);
}

bool Sound::IsPlaying() const {
    if (!handle_) return false;
    return ma_sound_is_playing(&static_cast<const Impl*>(handle_)->sound);
}

f32 Sound::GetVolume() const {
    if (!handle_) return 0.0f;
    return ma_sound_get_volume(&static_cast<const Impl*>(handle_)->sound);
}

f32 Sound::GetPitch() const {
    if (!handle_) return 1.0f;
    return ma_sound_get_pitch(&static_cast<const Impl*>(handle_)->sound);
}

} // namespace fern