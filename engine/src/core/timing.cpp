#include "fern/core/timing.hpp"
#include "fern/core/core.hpp"
#include <thread>
#include <chrono>

namespace fern {

void Time::Initialize(f32 fixed_timestep) {
    fixed_timestep_ = fixed_timestep;
    timing_.fixed_delta_time = fixed_timestep_;
    frame_start_ = std::chrono::steady_clock::now();
    last_frame_ = frame_start_;
    accumulator_ = 0.0f;
    FERN_LOG_INFO("Time", "Time system initialized (fixed timestep: {:.4f}s)", fixed_timestep_);
}

void Time::BeginFrame() {
    auto now = std::chrono::steady_clock::now();
    f32 raw_delta = std::chrono::duration<f32>(now - last_frame_).count();
    last_frame_ = now;

    // Apply time scale
    f32 scaled_delta = raw_delta * time_scale_;

    // Clamp large delta times (e.g., after debugger pause)
    constexpr f32 MAX_DELTA = 0.25f; // 4 FPS minimum
    scaled_delta = Clamp(scaled_delta, 0.0f, MAX_DELTA);

    timing_.delta_time = scaled_delta;
    timing_.total_time += scaled_delta;
    accumulator_ += scaled_delta;

    frame_start_ = now;
}

void Time::EndFrame() {
    auto now = std::chrono::steady_clock::now();
    f32 frame_time = std::chrono::duration<f32>(now - frame_start_).count();
    timing_.frame_time_ms = frame_time * 1000.0f;

    timing_.frame_count++;

    // FPS calculation (smoothed over ~1 second)
    fps_accumulator_ += timing_.delta_time;
    fps_frames_++;
    if (fps_accumulator_ >= 1.0f) {
        timing_.fps = fps_frames_;
        timing_.fps_smoothed = Lerp(timing_.fps_smoothed, static_cast<f32>(fps_frames_), 0.1f);
        fps_accumulator_ = 0.0f;
        fps_frames_ = 0;
    }
}

f64 Time::GetTotalTimePrecise() const {
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration<f64>(now - frame_start_).count() + timing_.total_time;
}

void Time::SleepToTargetFPS(i32 target_fps) {
    if (target_fps <= 0) return;

    f32 target_frame_ms = 1000.0f / static_cast<f32>(target_fps);
    f32 elapsed_ms = timing_.frame_time_ms;

    if (elapsed_ms < target_frame_ms) {
        f32 sleep_ms = target_frame_ms - elapsed_ms - 1.0f; // -1ms margin
        if (sleep_ms > 0.5f) {
            std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<i32>(sleep_ms)));
        }
    }
}

// =============================================================================
// GameTime Implementation
// =============================================================================

f32 GameTime::GetTimeOfDay() const {
    return (hour + minute / 60.0f + seconds / 3600.0f) / 24.0f;
}

std::string GameTime::ToString(bool show_seconds) const {
    if (show_seconds) {
        return std::format("Day {} {:02d}:{:02d}:{:02.0f}", day, hour, minute, seconds);
    }
    return std::format("Day {} {:02d}:{:02d}", day, hour, minute);
}

void GameTime::Advance(f32 delta_seconds, f32 day_length_minutes) {
    f32 seconds_per_day = day_length_minutes * 60.0f;
    f32 time_of_day = GetTimeOfDay() * seconds_per_day;
    time_of_day += delta_seconds;

    // Handle day rollover
    while (time_of_day >= seconds_per_day) {
        time_of_day -= seconds_per_day;
        day++;
    }

    // Convert back to hour/minute/second
    hour = static_cast<u32>(time_of_day / 3600.0f);
    minute = static_cast<u32>((time_of_day - hour * 3600.0f) / 60.0f);
    seconds = time_of_day - hour * 3600.0f - minute * 60.0f;
}

bool GameTime::operator<(const GameTime& other) const {
    if (day != other.day) return day < other.day;
    if (hour != other.hour) return hour < other.hour;
    if (minute != other.minute) return minute < other.minute;
    return seconds < other.seconds;
}

bool GameTime::operator==(const GameTime& other) const {
    return day == other.day && hour == other.hour &&
           minute == other.minute && seconds == other.seconds;
}

TimeOfDayPhase GetTimeOfDayPhase(const GameTime& time) {
    if (time.hour < 6) return TimeOfDayPhase::Night;
    if (time.hour < 8) return TimeOfDayPhase::Dawn;
    if (time.hour < 12) return TimeOfDayPhase::Morning;
    if (time.hour < 14) return TimeOfDayPhase::Noon;
    if (time.hour < 18) return TimeOfDayPhase::Afternoon;
    if (time.hour < 20) return TimeOfDayPhase::Evening;
    if (time.hour < 22) return TimeOfDayPhase::Dusk;
    return TimeOfDayPhase::LateNight;
}

} // namespace fern