#pragma once

// Fern Engine - Core Types and Utilities
// Common definitions used throughout the engine

#include <cstdint>
#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <chrono>
#include <filesystem>
#include <variant>

namespace fern {

// =============================================================================
// Fundamental Types
// =============================================================================

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

using i8  = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

using f32 = float;
using f64 = double;

using usize = size_t;

// Entity ID - 64-bit unique identifier
using EntityID = u64;
constexpr EntityID INVALID_ENTITY_ID = 0;

// Asset ID - stable string identifier
using AssetID = std::string;

// Time types
using TimePoint = std::chrono::steady_clock::time_point;
using Duration  = std::chrono::steady_clock::duration;
using Seconds   = std::chrono::duration<f32>;
using Milliseconds = std::chrono::milliseconds;

// =============================================================================
// Result/Error Types (custom implementation for C++20 compatibility)
// =============================================================================

enum class ErrorCode : u32 {
    None = 0,
    FileNotFound,
    InvalidFormat,
    OutOfMemory,
    InvalidArgument,
    NotInitialized,
    AlreadyInitialized,
    ResourceNotFound,
    ResourceLoadFailed,
    ShaderCompileFailed,
    ShaderLinkFailed,
    TextureLoadFailed,
    ModelLoadFailed,
    AudioLoadFailed,
    WindowCreationFailed,
    GLContextCreationFailed,
    InvalidOperation,
    SaveFailed,
    LoadFailed,
    CorruptedData,
    VersionMismatch,
    ModValidationFailed,
    ModLoadFailed,
    Unknown
};

struct Error {
    ErrorCode code = ErrorCode::None;
    std::string message;
    std::string file;
    int line = 0;

    Error() = default;
    Error(ErrorCode c, std::string_view msg, std::string_view f = "", int l = 0)
        : code(c), message(msg), file(f), line(l) {}

    explicit operator bool() const { return code != ErrorCode::None; }
    bool operator==(ErrorCode c) const { return code == c; }
};

// Custom Result type for C++20 (std::expected is C++23)
template<typename T>
class Result {
public:
    Result() = default;
    Result(const T& value) : data_(std::in_place_type<T>, value) {}
    Result(T&& value) : data_(std::in_place_type<T>, std::move(value)) {}
    Result(const Error& error) : data_(std::in_place_type<Error>, error) {}
    Result(Error&& error) : data_(std::in_place_type<Error>, std::move(error)) {}

    // Copy/move
    Result(const Result&) = default;
    Result(Result&&) = default;
    Result& operator=(const Result&) = default;
    Result& operator=(Result&&) = default;

    // Converting constructors from other Result types (if convertible)
    template<typename U>
    Result(const Result<U>& other) requires std::is_convertible_v<const U&, T> {
        if (other.has_value()) {
            data_.emplace<T>(other.value());
        } else {
            data_.emplace<Error>(other.error());
        }
    }

    template<typename U>
    Result(Result<U>&& other) requires std::is_convertible_v<U, T> {
        if (other.has_value()) {
            data_.emplace<T>(std::move(other).value());
        } else {
            data_.emplace<Error>(std::move(other).error());
        }
    }

    // Check if result has value
    explicit operator bool() const { return std::holds_alternative<T>(data_); }
    bool has_value() const { return std::holds_alternative<T>(data_); }
    bool has_error() const { return std::holds_alternative<Error>(data_); }

    // Access value
    T& value() & {
        if (!has_value()) std::terminate();
        return std::get<T>(data_);
    }
    const T& value() const& {
        if (!has_value()) std::terminate();
        return std::get<T>(data_);
    }
    T&& value() && {
        if (!has_value()) std::terminate();
        return std::get<T>(std::move(data_));
    }

    T* operator->() { return has_value() ? &std::get<T>(data_) : nullptr; }
    const T* operator->() const { return has_value() ? &std::get<T>(data_) : nullptr; }
    T& operator*() & { return value(); }
    const T& operator*() const& { return value(); }
    T&& operator*() && { return std::move(value()); }

    // Access error
    Error& error() & {
        if (!has_error()) std::terminate();
        return std::get<Error>(data_);
    }
    const Error& error() const& {
        if (!has_error()) std::terminate();
        return std::get<Error>(data_);
    }
    Error&& error() && {
        if (!has_error()) std::terminate();
        return std::get<Error>(std::move(data_));
    }

    // Error code comparison
    bool operator==(ErrorCode c) const { return has_error() && error().code == c; }

    // Value or default
    T value_or(T&& default_value) & {
        return has_value() ? std::move(value()) : std::move(default_value);
    }
    T value_or(T&& default_value) const& {
        return has_value() ? value() : std::move(default_value);
    }
    T value_or(T&& default_value) && {
        return has_value() ? std::move(value()) : std::move(default_value);
    }

private:
    std::variant<T, Error> data_;
};

// Specialization for void
template<>
class Result<void> {
public:
    Result() = default;
    Result(const Error& error) : error_(error) {}
    Result(Error&& error) : error_(std::move(error)) {}

    // Converting from Result<T> when T is void-compatible (always error)
    template<typename U>
    Result(const Result<U>& other) {
        if (other.has_error()) {
            error_ = other.error();
        }
    }

    template<typename U>
    Result(Result<U>&& other) {
        if (other.has_error()) {
            error_ = std::move(other).error();
        }
    }

    Result(const Result&) = default;
    Result(Result&&) = default;
    Result& operator=(const Result&) = default;
    Result& operator=(Result&&) = default;

    explicit operator bool() const { return !error_.has_value(); }
    bool has_value() const { return !error_.has_value(); }
    bool has_error() const { return error_.has_value(); }

    void value() const {
        if (has_error()) std::terminate();
    }

    Error& error() & {
        if (!has_error()) std::terminate();
        return *error_;
    }
    const Error& error() const& {
        if (!has_error()) std::terminate();
        return *error_;
    }
    Error&& error() && {
        if (!has_error()) std::terminate();
        return *std::move(error_);
    }

    bool operator==(ErrorCode c) const { return has_error() && error().code == c; }

private:
    std::optional<Error> error_;
};

// Helper for creating error results
template<typename T>
Result<T> MakeError(ErrorCode code, std::string_view msg, std::string_view file = "", int line = 0) {
    return Result<T>(Error(code, msg, file, line));
}

Result<void> MakeVoidError(ErrorCode code, std::string_view msg, std::string_view file = "", int line = 0) {
    return Result<void>(Error(code, msg, file, line));
}

// Helper macros for error creation
#define FERN_ERROR(code, msg) ::fern::Error(::fern::ErrorCode::code, msg, __FILE__, __LINE__)
#define FERN_RETURN_ERROR(code, msg) return ::fern::MakeError<int>(::fern::ErrorCode::code, msg, __FILE__, __LINE__)
#define FERN_RETURN_VOID_ERROR(code, msg) return ::fern::MakeVoidError(::fern::ErrorCode::code, msg, __FILE__, __LINE__)

// Template version that infers return type from context
#define FERN_RESULT_ERROR(code, msg) ::fern::MakeError<decltype((void)0, int())>(::fern::ErrorCode::code, msg, __FILE__, __LINE__)

// Better: use a template function instead of macro for typed results
// Usage: return fern::ErrorResult<T>(code, msg);
template<typename T>
Result<T> ErrorResult(ErrorCode code, std::string_view msg, std::string_view file = "", int line = 0) {
    return Result<T>(Error(code, msg, file, line));
}

inline Result<void> VoidErrorResult(ErrorCode code, std::string_view msg, std::string_view file = "", int line = 0) {
    return Result<void>(Error(code, msg, file, line));
}

// =============================================================================
// Logging
// =============================================================================

enum class LogLevel : u8 {
    Trace = 0,
    Debug,
    Info,
    Warn,
    Error,
    Critical
};

struct LogEntry {
    LogLevel level;
    std::string category;
    std::string message;
    std::string file;
    int line;
    TimePoint timestamp;
};

using LogCallback = void(*)(const LogEntry&);

void Log_SetCallback(LogCallback callback);
void Log_SetLevel(LogLevel level);
void Log_Write(LogLevel level, std::string_view category, std::string_view fmt, ...);

// Convenience macros
#define FERN_LOG_TRACE(cat, ...) ::fern::Log_Write(::fern::LogLevel::Trace, cat, __VA_ARGS__)
#define FERN_LOG_DEBUG(cat, ...) ::fern::Log_Write(::fern::LogLevel::Debug, cat, __VA_ARGS__)
#define FERN_LOG_INFO(cat, ...)  ::fern::Log_Write(::fern::LogLevel::Info,  cat, __VA_ARGS__)
#define FERN_LOG_WARN(cat, ...)  ::fern::Log_Write(::fern::LogLevel::Warn,  cat, __VA_ARGS__)
#define FERN_LOG_ERROR(cat, ...) ::fern::Log_Write(::fern::LogLevel::Error, cat, __VA_ARGS__)
#define FERN_LOG_CRITICAL(cat, ...) ::fern::Log_Write(::fern::LogLevel::Critical, cat, __VA_ARGS__)

// =============================================================================
// Assertions
// =============================================================================

#ifdef NDEBUG
    #define FERN_ASSERT(cond, ...) ((void)0)
    #define FERN_ASSERT_MSG(cond, msg, ...) ((void)0)
#else
    #define FERN_ASSERT(cond, ...) \
        do { \
            if (!(cond)) { \
                ::fern::Log_Write(::fern::LogLevel::Critical, "ASSERT", "Assertion failed: " #cond " at " __FILE__ ":" STRINGIFY(__LINE__)); \
                __debugbreak(); \
            } \
        } while(0)

    #define FERN_ASSERT_MSG(cond, msg, ...) \
        do { \
            if (!(cond)) { \
                ::fern::Log_Write(::fern::LogLevel::Critical, "ASSERT", msg " at " __FILE__ ":" STRINGIFY(__LINE__)); \
                __debugbreak(); \
            } \
        } while(0)
#endif

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

// =============================================================================
// Utility Functions
// =============================================================================

// Hash combine for custom types
template<typename T>
constexpr u64 HashCombine(u64 seed, const T& value) {
    return seed ^ (std::hash<T>{}(value) + 0x9e3779b97f4a7c15 + (seed << 6) + (seed >> 2));
}

// Align up to power of 2
constexpr usize AlignUp(usize value, usize alignment) {
    return (value + alignment - 1) & ~(alignment - 1);
}

// Clamp value
template<typename T>
constexpr T Clamp(T value, T min, T max) {
    return value < min ? min : (value > max ? max : value);
}

// Lerp
constexpr f32 Lerp(f32 a, f32 b, f32 t) {
    return a + (b - a) * t;
}

// =============================================================================
// Version Information
// =============================================================================

struct Version {
    u32 major = 0;
    u32 minor = 1;
    u32 patch = 0;
    std::string suffix; // e.g., "alpha", "beta", "rc1"

    std::string ToString() const;
    static Version Parse(std::string_view str);
    bool operator==(const Version& other) const;
    bool operator<(const Version& other) const;
};

constexpr Version ENGINE_VERSION{0, 1, 0, "alpha"};
constexpr Version GAME_VERSION{0, 1, 0, "alpha"};
constexpr u32 SAVE_SCHEMA_VERSION = 1;

} // namespace fern