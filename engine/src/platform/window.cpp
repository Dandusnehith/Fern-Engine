#include "fern/platform/window.hpp"
#include "fern/core/core.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>

namespace fern {

Window::~Window() {
    Destroy();
}

Window::Window(Window&& other) noexcept
    : window_(other.window_)
    , gl_context_(other.gl_context_)
    , width_(other.width_)
    , height_(other.height_)
    , drawable_width_(other.drawable_width_)
    , drawable_height_(other.drawable_height_)
    , dpi_scale_(other.dpi_scale_)
    , title_(std::move(other.title_))
    , fullscreen_(other.fullscreen_)
    , borderless_(other.borderless_)
    , minimized_(other.minimized_)
    , has_focus_(other.has_focus_)
    , vsync_(other.vsync_)
    , resize_callback_(std::move(other.resize_callback_))
    , focus_callback_(std::move(other.focus_callback_))
    , close_callback_(std::move(other.close_callback_)) {
    other.window_ = nullptr;
    other.gl_context_ = nullptr;
}

Window& Window::operator=(Window&& other) noexcept {
    if (this != &other) {
        Destroy();
        window_ = other.window_;
        gl_context_ = other.gl_context_;
        width_ = other.width_;
        height_ = other.height_;
        drawable_width_ = other.drawable_width_;
        drawable_height_ = other.drawable_height_;
        dpi_scale_ = other.dpi_scale_;
        title_ = std::move(other.title_);
        fullscreen_ = other.fullscreen_;
        borderless_ = other.borderless_;
        minimized_ = other.minimized_;
        has_focus_ = other.has_focus_;
        vsync_ = other.vsync_;
        resize_callback_ = std::move(other.resize_callback_);
        focus_callback_ = std::move(other.focus_callback_);
        close_callback_ = std::move(other.close_callback_);
        other.window_ = nullptr;
        other.gl_context_ = nullptr;
    }
    return *this;
}

Result<void> Window::Create(const WindowConfig& config) {
    if (window_) {
        return fern::VoidErrorResult(fern::ErrorCode::AlreadyInitialized, "Window already created");
    }

    title_ = config.title;
    width_ = config.width;
    height_ = config.height;
    fullscreen_ = config.fullscreen;
    borderless_ = config.borderless;
    vsync_ = config.vsync;

    // Initialize SDL video subsystem
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
        return fern::VoidErrorResult(fern::ErrorCode::WindowCreationFailed, std::format("SDL_InitSubSystem failed: {}", SDL_GetError()));
    }

    // Set OpenGL attributes
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    if (config.opengl_debug) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
    }

    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, config.width > 0 ? 1 : 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4);

    // Window flags
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN;
    if (config.resizable) flags |= SDL_WINDOW_RESIZABLE;
    if (config.high_dpi) flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;

    // Create window
    window_ = SDL_CreateWindow(
        config.title.c_str(),
        config.width,
        config.height,
        flags
    );

    if (!window_) {
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return fern::VoidErrorResult(fern::ErrorCode::WindowCreationFailed, std::format("SDL_CreateWindow failed: {}", SDL_GetError()));
    }

    // Set position if specified
    if (config.x >= 0 && config.y >= 0) {
        SDL_SetWindowPosition(window_, config.x, config.y);
    } else {
        SDL_SetWindowPosition(window_, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }

    // Create OpenGL context
    gl_context_ = SDL_GL_CreateContext(window_);
    if (!gl_context_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return fern::VoidErrorResult(fern::ErrorCode::GLContextCreationFailed, std::format("SDL_GL_CreateContext failed: {}", SDL_GetError()));
    }

    // Make context current
    SDL_GL_MakeCurrent(window_, gl_context_);

    // Set VSync
    SDL_GL_SetSwapInterval(vsync_ ? 1 : 0);

    // Apply fullscreen/borderless
    if (fullscreen_) {
        SDL_SetWindowFullscreen(window_, true);
    }
    if (borderless_) {
        SDL_SetWindowBordered(window_, false);
    }

    // Show window
    SDL_ShowWindow(window_);

    // Get actual drawable size (may differ on high-DPI)
    UpdateDrawableSize();

    // Get DPI scale
    dpi_scale_ = SDL_GetWindowDisplayScale(window_);

    FERN_LOG_INFO("Window", "Created window: {}x{} (drawable: {}x{}), DPI scale: {:.2f}",
        width_, height_, drawable_width_, drawable_height_, dpi_scale_);

    return {};
}

void Window::Destroy() {
    if (gl_context_) {
        SDL_GL_DestroyContext(gl_context_);
        gl_context_ = nullptr;
    }
    if (window_) {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    FERN_LOG_INFO("Window", "Window destroyed");
}

void Window::PollEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_EVENT_WINDOW_RESIZED:
                width_ = event.window.data1;
                height_ = event.window.data2;
                UpdateDrawableSize();
                if (resize_callback_) {
                    resize_callback_(width_, height_);
                }
                break;

            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
                UpdateDrawableSize();
                if (resize_callback_) {
                    resize_callback_(width_, height_);
                }
                break;

            case SDL_EVENT_WINDOW_MINIMIZED:
                minimized_ = true;
                break;

            case SDL_EVENT_WINDOW_RESTORED:
                minimized_ = false;
                break;

            case SDL_EVENT_WINDOW_FOCUS_GAINED:
                has_focus_ = true;
                if (focus_callback_) focus_callback_(true);
                break;

            case SDL_EVENT_WINDOW_FOCUS_LOST:
                has_focus_ = false;
                if (focus_callback_) focus_callback_(false);
                break;

            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
                if (close_callback_ && !close_callback_()) {
                    // Close prevented
                }
                break;

            default:
                break;
        }
    }
}

void Window::SwapBuffers() const {
    if (window_ && gl_context_) {
        SDL_GL_SwapWindow(window_);
    }
}

void Window::SetTitle(std::string_view title) {
    title_ = title;
    if (window_) {
        SDL_SetWindowTitle(window_, title.data());
    }
}

void Window::SetSize(i32 width, i32 height) {
    if (window_) {
        SDL_SetWindowSize(window_, width, height);
        width_ = width;
        height_ = height;
        UpdateDrawableSize();
    }
}

void Window::SetFullscreen(bool fullscreen) {
    if (window_ && fullscreen_ != fullscreen) {
        fullscreen_ = fullscreen;
        SDL_SetWindowFullscreen(window_, fullscreen);
    }
}

void Window::SetBorderless(bool borderless) {
    if (window_ && borderless_ != borderless) {
        borderless_ = borderless;
        SDL_SetWindowBordered(window_, !borderless);
    }
}

void Window::SetVSync(bool enabled) {
    vsync_ = enabled;
    if (gl_context_) {
        SDL_GL_SetSwapInterval(enabled ? 1 : 0);
    }
}

void Window::SetMouseGrab(bool grabbed) {
    if (window_) {
        SDL_SetWindowMouseGrab(window_, grabbed);
        SDL_SetWindowRelativeMouseMode(window_, grabbed);
    }
}

void Window::SetMouseVisible(bool visible) {
    if (visible) {
        SDL_ShowCursor();
    } else {
        SDL_HideCursor();
    }
}

void Window::UpdateDrawableSize() {
    if (window_) {
        SDL_GetWindowSizeInPixels(window_, &drawable_width_, &drawable_height_);
    }
}

} // namespace fern