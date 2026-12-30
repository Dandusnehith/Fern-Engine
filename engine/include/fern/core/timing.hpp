#pragma once

// Fern Engine - Timing and Frame Management

#include "fern/core/core.hpp"

namespace fern {

// =============================================================================
// Frame Timing
// =============================================================================

struct FrameTiming {
    f32 delta_time = 0.0f;        // Time since last frame (seconds)
    f32 fixed_delta_time = 1.0f / 60.0f; // Fixed timestep for simulation
    f32 total_time = 0.0f;        // Total time since start (seconds)
    f32 frame_time_ms = 0.0f;     // Frame time in milliseconds
    u64 frame_count = 0;          // Total frames rendered
    u32 fps = 0;                  // Current FPS
    f32 fps_smoothed = 0.0f;      // Smoothed FPS
    f32 interpolation_alpha = 0.0f; // For fixed timestep interpolation
};

class Time {
public:
    Time() = default;

    // Initialize with target fixed timestep (default 60 Hz)
    void Initialize(f32 fixed_timestep = 1.0f / 60.0f);

    // Call once per frame start
    void BeginFrame();

    // Call after simulation, before render
    void EndFrame();

    // Get current timing info
    const FrameTiming& GetTiming() const { return timing_; }

    // Get time since start (high precision)
    f64 GetTotalTimePrecise() const;

    // Sleep to maintain target framerate
    void SleepToTargetFPS(i32 target_fps);

    // Set time scale (for slow motion, pause, etc.)
    void SetTimeScale(f32 scale) { time_scale_ = Clamp(scale, 0.0f, 10.0f); }
    f32 GetTimeScale() const { return time_scale_; }

    // Pause/unpause (sets time scale to 0/1)
    void SetPaused(bool paused) { time_scale_ = paused ? 0.0f : 1.0f; }
    bool IsPaused() const { return time_scale_ == 0.0f; }

private:
    FrameTiming timing_;
    TimePoint frame_start_;
    TimePoint last_frame_;
    f32 time_scale_ = 1.0f;
    f32 accumulator_ = 0.0f;
    f32 fixed_timestep_ = 1.0f / 60.0f;
    f32 fps_accumulator_ = 0.0f;
    u32 fps_frames_ = 0;
};

// =============================================================================
// In-Game Time (separate from real time)
// =============================================================================

struct GameTime {
    u32 day = 1;
    u32 hour = 6;      // 0-23
    u32 minute = 0;    // 0-59
    f32 seconds = 0.0f; // 0-59.999

    // Time of day as 0.0-1.0 (0 = midnight, 0.25 = 6am, 0.5 = noon, 0.75 = 6pm)
    f32 GetTimeOfDay() const;

    // Formatted string
    std::string ToString(bool show_seconds = false) const;

    // Advance by seconds
    void Advance(f32 seconds, f32 day_length_minutes = 24.0f); // default: 24 min = 1 day

    // Comparison
    bool operator<(const GameTime& other) const;
    bool operator==(const GameTime& other) const;
};

enum class TimeOfDayPhase : u8 {
    Night = 0,      // 0:00 - 5:59
    Dawn,           // 6:00 - 7:59
    Morning,        // 8:00 - 11:59
    Noon,           // 12:00 - 13:59
    Afternoon,      // 14:00 - 17:59
    Evening,        // 18:00 - 19:59
    Dusk,           // 20:00 - 21:59
    LateNight       // 22:00 - 23:59
};

TimeOfDayPhase GetTimeOfDayPhase(const GameTime& time);

// =============================================================================
// Weather
// =============================================================================

enum class WeatherType : u8 {
    Clear = 0,
    Cloudy,
    Rain,
    Storm,
    Snow,
    Fog
};

struct WeatherState {
    WeatherType current = WeatherType::Clear;
    WeatherType target = WeatherType::Clear;
    f32 transition_progress = 1.0f; // 0.0 = transitioning, 1.0 = stable
    f32 intensity = 0.5f;           // 0.0 - 1.0
    f32 wind_speed = 0.0f;
    f32 wind_direction = 0.0f;      // radians
    u32 change_timer = 0;           // minutes until next change
};

} // namespace fern