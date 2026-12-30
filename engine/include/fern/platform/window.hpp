#pragma once

// Fern Engine - Window Management (SDL3)

#include "fern/core/core.hpp"
#include <SDL3/SDL_video.h>
#include <string>
#include <functional>

namespace fern {

// =============================================================================
// Window Configuration
// =============================================================================

struct WindowConfig {
    std::string title = "Fernhollow";
    i32 width = 1920;
    i32 height = 1080;
    i32 x = -1; // -1 = centered
    i32 y = -1;
    bool fullscreen = false;
    bool borderless = false;
    bool resizable = true;
    bool vsync = true;
    bool high_dpi = true;
    bool opengl_debug = false;
};

// =============================================================================
// Window Class
// =============================================================================

class Window {
public:
    Window() = default;
    ~Window();

    // Non-copyable, movable
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;
    Window(Window&& other) noexcept;
    Window& operator=(Window&& other) noexcept;

    // Create window with config
    Result<void> Create(const WindowConfig& config);

    // Destroy window
    void Destroy();

    // Poll events (call once per frame)
    void PollEvents();

    // Swap buffers
    void SwapBuffers() const;

    // Getters
    bool IsValid() const { return window_ != nullptr; }
    void* GetNativeHandle() const { return window_; }
    i32 GetWidth() const { return width_; }
    i32 GetHeight() const { return height_; }
    i32 GetDrawableWidth() const { return drawable_width_; }
    i32 GetDrawableHeight() const { return drawable_height_; }
    f32 GetAspectRatio() const { return static_cast<f32>(width_) / static_cast<f32>(height_); }
    f32 GetDPIScale() const { return dpi_scale_; }
    const std::string& GetTitle() const { return title_; }
    bool IsFullscreen() const { return fullscreen_; }
    bool IsMinimized() const { return minimized_; }
    bool HasFocus() const { return has_focus_; }

    // Setters
    void SetTitle(std::string_view title);
    void SetSize(i32 width, i32 height);
    void SetFullscreen(bool fullscreen);
    void SetBorderless(bool borderless);
    void SetVSync(bool enabled);
    void SetMouseGrab(bool grabbed);
    void SetMouseVisible(bool visible);

    // Callbacks
    using ResizeCallback = std::function<void(i32, i32)>;
    using FocusCallback = std::function<void(bool)>;
    using CloseCallback = std::function<bool()>; // return true to allow close

    void SetResizeCallback(ResizeCallback cb) { resize_callback_ = std::move(cb); }
    void SetFocusCallback(FocusCallback cb) { focus_callback_ = std::move(cb); }
    void SetCloseCallback(CloseCallback cb) { close_callback_ = std::move(cb); }

private:
    SDL_Window* window_ = nullptr;
    SDL_GLContext gl_context_ = nullptr;

    i32 width_ = 0;
    i32 height_ = 0;
    i32 drawable_width_ = 0;
    i32 drawable_height_ = 0;
    f32 dpi_scale_ = 1.0f;
    std::string title_;
    bool fullscreen_ = false;
    bool borderless_ = false;
    bool minimized_ = false;
    bool has_focus_ = true;
    bool vsync_ = true;

    ResizeCallback resize_callback_;
    FocusCallback focus_callback_;
    CloseCallback close_callback_;

    void UpdateDrawableSize();
};

} // namespace fern