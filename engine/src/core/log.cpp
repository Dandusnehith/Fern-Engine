#include "fern/core/core.hpp"
#include <cstdio>
#include <ctime>
#include <mutex>
#include <format>
#include <cstdarg>

namespace fern {

static LogLevel g_log_level = LogLevel::Info;
static LogCallback g_log_callback = nullptr;
static std::mutex g_log_mutex;

void Log_SetCallback(LogCallback callback) {
    std::lock_guard lock(g_log_mutex);
    g_log_callback = callback;
}

void Log_SetLevel(LogLevel level) {
    std::lock_guard lock(g_log_mutex);
    g_log_level = level;
}

static const char* LevelToString(LogLevel level) {
    switch (level) {
        case LogLevel::Trace:    return "TRACE";
        case LogLevel::Debug:    return "DEBUG";
        case LogLevel::Info:     return "INFO ";
        case LogLevel::Warn:     return "WARN ";
        case LogLevel::Error:    return "ERROR";
        case LogLevel::Critical: return "CRIT ";
        default:                 return "UNKWN";
    }
}

static std::string FormatTime(const TimePoint& /*tp*/) {
    auto now = std::chrono::system_clock::now();
    auto tt = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;

    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%H:%M:%S", std::localtime(&tt));
    return std::format("{}.{:03d}", buffer, ms.count());
}

void Log_Write(LogLevel level, std::string_view category, std::string_view fmt, ...) {
    if (level < g_log_level) return;

    va_list args;
    va_start(args, fmt);

    // Format the message
    char buffer[2048];
    int len = std::vsnprintf(buffer, sizeof(buffer), fmt.data(), args);
    va_end(args);

    if (len < 0) return;

    LogEntry entry;
    entry.level = level;
    entry.category = std::string(category);
    entry.message = std::string(buffer, len);
    entry.timestamp = std::chrono::steady_clock::now();

    // Default console output
    {
        std::lock_guard lock(g_log_mutex);
        auto time_str = FormatTime(entry.timestamp);
        std::fprintf(stderr, "[%s] [%s] [%s] %s\n",
            time_str.c_str(), LevelToString(level), category.data(), entry.message.c_str());
        std::fflush(stderr);
    }

    // Custom callback
    if (g_log_callback) {
        g_log_callback(entry);
    }
}

} // namespace fern