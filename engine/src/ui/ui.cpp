#include "fern/ui/ui.hpp"
#include "fern/core/core.hpp"
#include "fern/platform/input.hpp"
#include "fern/render/renderer.hpp"
#include <algorithm>

namespace fern {

// =============================================================================
// UIContext Implementation
// =============================================================================

void UIContext::BeginFrame(i32 width, i32 height, f32 dt, const InputState& input) {
    width_ = width;
    height_ = height;
    dt_ = dt;
    input_ = input;

    // Reset frame state
    hot_widget_ = 0;
    widget_states_.clear();
    layout_stack_.clear();
    panel_stack_.clear();
    scroll_stack_.clear();

    // Default layout
    layout_stack_.push_back({});
    layout_stack_.back().start_pos = {style_.padding, style_.padding};
    layout_stack_.back().cursor = layout_stack_.back().start_pos;

    ProcessInput();
}

void UIContext::EndFrame() {
    // Render would happen here - for now just clear
}

void UIContext::PushLayout(UIOrientation orient, f32 spacing) {
    LayoutState ls;
    ls.orientation = orient;
    ls.spacing = spacing >= 0 ? spacing : style_.spacing;
    ls.cursor = {style_.padding, style_.padding};
    ls.start_pos = ls.cursor;
    layout_stack_.push_back(ls);
}

void UIContext::PopLayout() {
    if (layout_stack_.size() > 1) layout_stack_.pop_back();
}

void UIContext::SetNextWidgetSize(const glm::vec2& size) {
    if (!layout_stack_.empty()) {
        layout_stack_.back().max_width = size.x;
        layout_stack_.back().line_height = size.y;
    }
}

void UIContext::SetNextWidgetPos(const glm::vec2& pos, UIAnchor anchor) {
    // Implementation would calculate position based on anchor
    (void)anchor;
    if (!layout_stack_.empty()) {
        layout_stack_.back().cursor = pos;
    }
}

UIContext::WidgetState* UIContext::GetWidgetState(u32 id) {
    for (auto& ws : widget_states_) {
        if (ws.id == id) return &ws;
    }
    widget_states_.push_back({});
    widget_states_.back().id = id;
    return &widget_states_.back();
}

void UIContext::ProcessInput() {
    // Check hover
    if (active_widget_ == 0) {
        for (auto it = widget_states_.rbegin(); it != widget_states_.rend(); ++it) {
            if (it->rect.Contains(input_.GetMousePos())) {
                hot_widget_ = it->id;
                break;
            }
        }
    } else {
        hot_widget_ = active_widget_;
    }

    // Click handling
    if (input_.IsMousePressed(MouseButton::Left)) {
        if (hot_widget_ != 0) {
            active_widget_ = hot_widget_;
            auto* ws = GetWidgetState(active_widget_);
            ws->active = true;
            ws->clicked = true;

            // Double click detection
            auto now = std::chrono::steady_clock::now().time_since_epoch().count() * 1e-9;
            if (active_widget_ == last_clicked_widget_ && now - last_click_time_ < 0.3) {
                ws->double_clicked = true;
            }
            last_clicked_widget_ = active_widget_;
            last_click_time_ = now;
        } else {
            active_widget_ = 0;
        }
    }

    if (input_.IsMouseReleased(MouseButton::Left)) {
        active_widget_ = 0;
        for (auto& ws : widget_states_) {
            ws.active = false;
        }
    }

    // Focus
    if (input_.IsKeyPressed(KeyCode::Tab)) {
        // Cycle focus
    }
}

void UIContext::LayoutWidget(WidgetState& ws, const glm::vec2& size) {
    auto& layout = layout_stack_.back();

    glm::vec2 pos = layout.cursor;
    glm::vec2 widget_size = size;
    if (widget_size.x <= 0) widget_size.x = layout.max_width > 0 ? layout.max_width : 200.0f;
    if (widget_size.y <= 0) widget_size.y = style_.font_size + style_.padding * 2;

    ws.rect = {pos, widget_size};

    // Advance cursor
    if (layout.orientation == UIOrientation::Horizontal) {
        layout.cursor.x += widget_size.x + layout.spacing;
        layout.line_height = std::max(layout.line_height, widget_size.y);
    } else {
        layout.cursor.y += widget_size.y + layout.spacing;
        layout.max_width = std::max(layout.max_width, widget_size.x);
    }
}

void UIContext::DrawWidget(const WidgetState& ws, std::string_view label, bool is_button) {
    // This would use the renderer to draw
    // For now, placeholder
    (void)ws; (void)label; (void)is_button;
}

void UIContext::DrawPanel(const UIRect& rect, std::string_view title) {
    (void)rect; (void)title;
}

void UIContext::DrawTextUI(const std::string& text, const UIRect& rect, bool wrapped, f32 wrap_width) {
    (void)text; (void)rect; (void)wrapped; (void)wrap_width;
}

// =============================================================================
// Widgets
// =============================================================================

bool UIContext::Button(std::string_view label, u32 id) {
    if (id == 0) id = next_widget_id_++;
    WidgetState* ws = GetWidgetState(id);

    glm::vec2 size = {0, 0}; // Auto-size
    LayoutWidget(*ws, size);

    ws->hovered = (hot_widget_ == id);
    ws->focused = (focus_widget_ == id);

    bool clicked = ws->clicked && ws->hovered;
    ws->clicked = false;

    // Visual feedback would be in DrawWidget
    DrawWidget(*ws, label, true);

    return clicked;
}

bool UIContext::Checkbox(std::string_view label, bool& value, u32 id) {
    if (id == 0) id = next_widget_id_++;
    WidgetState* ws = GetWidgetState(id);

    LayoutWidget(*ws, {0, 0});

    ws->hovered = (hot_widget_ == id);
    if (ws->clicked && ws->hovered) {
        value = !value;
        ws->value_changed = true;
    }
    ws->clicked = false;

    DrawWidget(*ws, label, false);
    return ws->value_changed;
}

f32 UIContext::Slider(std::string_view label, f32 value, f32 min, f32 max, u32 id) {
    if (id == 0) id = next_widget_id_++;
    WidgetState* ws = GetWidgetState(id);

    LayoutWidget(*ws, {200, 0});

    ws->hovered = (hot_widget_ == id);
    if (ws->active && ws->hovered) {
        // Drag to change value
        f32 t = (input_.mouse_x - ws->rect.pos.x) / ws->rect.size.x;
        t = Clamp(t, 0.0f, 1.0f);
        value = min + t * (max - min);
        ws->value_changed = true;
    }
    ws->clicked = false;

    DrawWidget(*ws, label, false);
    return value;
}

void UIContext::Text(std::string_view text) {
    u32 id = next_widget_id_++;
    WidgetState* ws = GetWidgetState(id);
    LayoutWidget(*ws, {0, style_.font_size + style_.padding * 2});
    DrawTextUI(std::string(text), ws->rect, false, 0.0f);
}

void UIContext::TextWrapped(std::string_view text, f32 wrap_width) {
    u32 id = next_widget_id_++;
    WidgetState* ws = GetWidgetState(id);
    LayoutWidget(*ws, {wrap_width, style_.font_size + style_.padding * 2});
    DrawTextUI(std::string(text), ws->rect, true, wrap_width);
}

std::string UIContext::InputText(std::string_view label, std::string& buffer, u32 id) {
    if (id == 0) id = next_widget_id_++;
    WidgetState* ws = GetWidgetState(id);

    LayoutWidget(*ws, {200, 0});

    ws->hovered = (hot_widget_ == id);
    if (ws->clicked && ws->hovered) {
        focus_widget_ = id;
    }

    if (focus_widget_ == id) {
        for (char c : input_.text_input) {
            if (c >= 32 && c < 127) buffer.push_back(c);
        }
        if (input_.IsKeyPressed(KeyCode::Backspace) && !buffer.empty()) {
            buffer.pop_back();
        }
        if (input_.IsKeyPressed(KeyCode::Enter) || input_.IsKeyPressed(KeyCode::Escape)) {
            focus_widget_ = 0;
        }
    }
    ws->clicked = false;

    DrawWidget(*ws, std::string(label) + ": " + buffer, false);
    return buffer;
}

bool UIContext::Combo(std::string_view label, int& current, const std::vector<std::string>& items, u32 id) {
    if (id == 0) id = next_widget_id_++;
    WidgetState* ws = GetWidgetState(id);

    LayoutWidget(*ws, {200, 0});

    ws->hovered = (hot_widget_ == id);
    if (ws->clicked && ws->hovered) {
        // Toggle dropdown
    }
    ws->clicked = false;

    DrawWidget(*ws, std::string(label) + ": " + (current >= 0 && current < (int)items.size() ? items[current] : ""), false);
    return false; // Would return true if changed
}

void UIContext::Separator() {
    u32 id = next_widget_id_++;
    WidgetState* ws = GetWidgetState(id);
    LayoutWidget(*ws, {0, 2});
    DrawWidget(*ws, "", false);
}

void UIContext::Spacing(f32 amount) {
    u32 id = next_widget_id_++;
    WidgetState* ws = GetWidgetState(id);
    LayoutWidget(*ws, {0, amount >= 0 ? amount : style_.spacing});
}

void UIContext::BeginPanel(std::string_view title, UIRect rect, u32 id) {
    if (id == 0) id = next_widget_id_++;
    panel_stack_.push_back(rect);
    PushLayout(UIOrientation::Vertical);
    layout_stack_.back().cursor = rect.pos + glm::vec2(style_.padding, style_.padding + 20); // Title bar
    layout_stack_.back().start_pos = layout_stack_.back().cursor;

    // Store panel ID for EndPanel
    (void)title;
}

void UIContext::EndPanel() {
    if (!panel_stack_.empty()) panel_stack_.pop_back();
    PopLayout();
}

void UIContext::BeginScrollArea(UIRect rect, u32 id) {
    if (id == 0) id = next_widget_id_++;
    scroll_stack_.push_back(rect);
    PushLayout(UIOrientation::Vertical);
    layout_stack_.back().cursor = rect.pos;
    layout_stack_.back().start_pos = rect.pos;
    (void)id;
}

void UIContext::EndScrollArea() {
    if (!scroll_stack_.empty()) scroll_stack_.pop_back();
    PopLayout();
}

bool UIContext::IsMouseOver(u32 widget_id) const {
    return hot_widget_ == widget_id;
}

bool UIContext::IsWidgetFocused(u32 widget_id) const {
    return focus_widget_ == widget_id;
}

bool UIContext::IsWidgetActive(u32 widget_id) const {
    return active_widget_ == widget_id;
}

} // namespace fern