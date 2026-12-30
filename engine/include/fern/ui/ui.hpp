#pragma once

// Fern Engine - UI System (Immediate Mode)

#include "fern/core/core.hpp"
#include "fern/platform/input.hpp"
#include <functional>
#include <string>
#include <vector>
#include <glm/glm.hpp>

namespace fern {

// =============================================================================
// UI Types
// =============================================================================

enum class UIAnchor : u8 {
    TopLeft = 0,
    TopCenter,
    TopRight,
    CenterLeft,
    Center,
    CenterRight,
    BottomLeft,
    BottomCenter,
    BottomRight
};

enum class UIOrientation : u8 {
    Horizontal = 0,
    Vertical
};

struct UIStyle {
    // Colors
    glm::vec4 bg_color = {0.1f, 0.1f, 0.1f, 0.9f};
    glm::vec4 border_color = {0.3f, 0.3f, 0.3f, 1.0f};
    glm::vec4 text_color = {1, 1, 1, 1};
    glm::vec4 accent_color = {0.4f, 0.6f, 0.4f, 1.0f};
    glm::vec4 hover_color = {0.5f, 0.7f, 0.5f, 1.0f};
    glm::vec4 press_color = {0.3f, 0.5f, 0.3f, 1.0f};
    glm::vec4 disabled_color = {0.5f, 0.5f, 0.5f, 0.5f};

    // Metrics
    f32 padding = 8.0f;
    f32 spacing = 4.0f;
    f32 border_width = 1.0f;
    f32 corner_radius = 4.0f;
    f32 font_size = 16.0f;
};

struct UIRect {
    glm::vec2 pos = {0, 0};
    glm::vec2 size = {0, 0};

    bool Contains(const glm::vec2& point) const {
        return point.x >= pos.x && point.x <= pos.x + size.x &&
               point.y >= pos.y && point.y <= pos.y + size.y;
    }
};

enum class UIEventType : u8 {
    None = 0,
    Click,
    DoubleClick,
    HoverBegin,
    HoverEnd,
    DragBegin,
    Drag,
    DragEnd,
    FocusGain,
    FocusLoss,
    ValueChanged,
    TextInput
};

struct UIEvent {
    UIEventType type = UIEventType::None;
    u32 widget_id = 0;
    glm::vec2 mouse_pos = {0, 0};
    std::string text;
    bool consumed = false;
};

// =============================================================================
// UI Context
// =============================================================================

class UIContext {
public:
    UIContext() = default;

    // Frame control
    void BeginFrame(i32 width, i32 height, f32 dt, const InputState& input);
    void EndFrame();

    // Style
    const UIStyle& GetStyle() const { return style_; }
    void SetStyle(const UIStyle& s) { style_ = s; }

    // Layout
    void PushLayout(UIOrientation orient, f32 spacing = -1);
    void PopLayout();
    void SetNextWidgetSize(const glm::vec2& size);
    void SetNextWidgetPos(const glm::vec2& pos, UIAnchor anchor = UIAnchor::TopLeft);

    // Widgets
    bool Button(std::string_view label, u32 id = 0);
    bool Checkbox(std::string_view label, bool& value, u32 id = 0);
    f32 Slider(std::string_view label, f32 value, f32 min, f32 max, u32 id = 0);
    void Text(std::string_view text);
    void TextWrapped(std::string_view text, f32 wrap_width);
    std::string InputText(std::string_view label, std::string& buffer, u32 id = 0);
    bool Combo(std::string_view label, int& current, const std::vector<std::string>& items, u32 id = 0);
    void Separator();
    void Spacing(f32 amount = -1);

    // Panels
    void BeginPanel(std::string_view title, UIRect rect, u32 id = 0);
    void EndPanel();
    void BeginScrollArea(UIRect rect, u32 id = 0);
    void EndScrollArea();

    // Input handling
    bool IsMouseOver(u32 widget_id) const;
    bool IsWidgetFocused(u32 widget_id) const;
    bool IsWidgetActive(u32 widget_id) const;

    // Getters
    const InputState& GetInput() const { return input_; }
    f32 GetDT() const { return dt_; }
    i32 GetWidth() const { return width_; }
    i32 GetHeight() const { return height_; }

    // Font (placeholder - would integrate with stb_truetype or similar)
    void SetFont(void* font_atlas) { font_atlas_ = font_atlas; }
    void* GetFont() const { return font_atlas_; }

private:
    struct LayoutState {
        UIOrientation orientation = UIOrientation::Vertical;
        f32 spacing = 4.0f;
        glm::vec2 cursor = {0, 0};
        glm::vec2 start_pos = {0, 0};
        f32 max_width = 0;
        f32 line_height = 0;
    };

    struct WidgetState {
        u32 id = 0;
        UIRect rect;
        bool hovered = false;
        bool active = false;
        bool focused = false;
        bool clicked = false;
        bool double_clicked = false;
        bool value_changed = false;
    };

    UIStyle style_;
    InputState input_;
    f32 dt_ = 0.0f;
    i32 width_ = 0;
    i32 height_ = 0;
    void* font_atlas_ = nullptr;

    std::vector<LayoutState> layout_stack_;
    std::vector<WidgetState> widget_states_;
    std::vector<UIRect> panel_stack_;
    std::vector<UIRect> scroll_stack_;

    u32 next_widget_id_ = 1;
    u32 hot_widget_ = 0;
    u32 active_widget_ = 0;
    u32 focus_widget_ = 0;
    u32 last_clicked_widget_ = 0;
    f64 last_click_time_ = 0;

    // Internal
    WidgetState* GetWidgetState(u32 id);
    void ProcessInput();
    void LayoutWidget(WidgetState& ws, const glm::vec2& size);
    void DrawWidget(const WidgetState& ws, std::string_view label, bool is_button);
    void DrawPanel(const UIRect& rect, std::string_view title);
    void DrawTextUI(const std::string& text, const UIRect& rect, bool wrapped, f32 wrap_width);
};

} // namespace fern