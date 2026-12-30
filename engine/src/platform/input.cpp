#include "fern/platform/input.hpp"
#include "fern/core/core.hpp"
#include <SDL3/SDL.h>
#include <algorithm>

namespace fern {

bool InputAction::IsTriggered(const InputState& state) const {
    if (keyboard_primary != KeyCode::Unknown && state.IsKeyPressed(keyboard_primary)) return true;
    if (keyboard_secondary != KeyCode::Unknown && state.IsKeyPressed(keyboard_secondary)) return true;
    if (mouse_button != MouseButton::Count && state.IsMousePressed(mouse_button)) return true;
    if (gamepad_button != GamepadButton::Count && state.IsGamepadPressed(gamepad_button)) return true;
    if (is_axis && gamepad_axis != GamepadAxis::Count) {
        return std::abs(state.GetGamepadAxis(gamepad_axis)) > axis_threshold;
    }
    return false;
}

f32 InputAction::GetAxisValue(const InputState& state) const {
    if (is_axis && gamepad_axis != GamepadAxis::Count) {
        return state.GetGamepadAxis(gamepad_axis);
    }
    // Digital axis from keys/buttons
    f32 value = 0.0f;
    if (keyboard_primary != KeyCode::Unknown && state.IsKeyDown(keyboard_primary)) value += 1.0f;
    if (keyboard_secondary != KeyCode::Unknown && state.IsKeyDown(keyboard_secondary)) value -= 1.0f;
    if (mouse_button != MouseButton::Count && state.IsMouseDown(mouse_button)) value += 1.0f;
    if (gamepad_button != GamepadButton::Count && state.IsGamepadDown(gamepad_button)) value += 1.0f;
    return value;
}

void InputManager::Initialize(void* sdl_window) {
    sdl_window_ = sdl_window;

    // Register default actions
    RegisterAction({"move_up", "Move Up", KeyCode::W, KeyCode::Up, MouseButton::Count, GamepadButton::DPUp});
    RegisterAction({"move_down", "Move Down", KeyCode::S, KeyCode::Down, MouseButton::Count, GamepadButton::DPDown});
    RegisterAction({"move_left", "Move Left", KeyCode::A, KeyCode::Left, MouseButton::Count, GamepadButton::DPLeft});
    RegisterAction({"move_right", "Move Right", KeyCode::D, KeyCode::Right, MouseButton::Count, GamepadButton::DPRight});
    RegisterAction({"interact", "Interact", KeyCode::E, KeyCode::Unknown, MouseButton::Left, GamepadButton::South});
    RegisterAction({"inventory", "Open Inventory", KeyCode::I, KeyCode::Unknown, MouseButton::Count, GamepadButton::West});
    RegisterAction({"journal", "Open Journal", KeyCode::J, KeyCode::Unknown, MouseButton::Count, GamepadButton::North});
    RegisterAction({"map", "Open Map", KeyCode::M, KeyCode::Unknown, MouseButton::Count, GamepadButton::East});
    RegisterAction({"pause", "Pause Menu", KeyCode::Escape, KeyCode::Unknown, MouseButton::Count, GamepadButton::Start});
    RegisterAction({"run", "Run Modifier", KeyCode::LeftShift, KeyCode::RightShift});
    RegisterAction({"quick_1", "Quickbar Slot 1", KeyCode::Num1});
    RegisterAction({"quick_2", "Quickbar Slot 2", KeyCode::Num2});
    RegisterAction({"quick_3", "Quickbar Slot 3", KeyCode::Num3});
    RegisterAction({"quick_4", "Quickbar Slot 4", KeyCode::Num4});
    RegisterAction({"quick_5", "Quickbar Slot 5", KeyCode::Num5});
    RegisterAction({"quick_6", "Quickbar Slot 6", KeyCode::Num6});
    RegisterAction({"quick_7", "Quickbar Slot 7", KeyCode::Num7});
    RegisterAction({"quick_8", "Quickbar Slot 8", KeyCode::Num8});
    RegisterAction({"quick_9", "Quickbar Slot 9", KeyCode::Num9});
    RegisterAction({"quick_0", "Quickbar Slot 10", KeyCode::Num0});

    // Movement axes (for analog stick)
    RegisterAction({"move_x", "Move Horizontal", KeyCode::Unknown, KeyCode::Unknown, MouseButton::Count, GamepadButton::Count, true, GamepadAxis::LeftX});
    RegisterAction({"move_y", "Move Vertical", KeyCode::Unknown, KeyCode::Unknown, MouseButton::Count, GamepadButton::Count, true, GamepadAxis::LeftY});
    RegisterAction({"look_x", "Look Horizontal", KeyCode::Unknown, KeyCode::Unknown, MouseButton::Count, GamepadButton::Count, true, GamepadAxis::RightX});
    RegisterAction({"look_y", "Look Vertical", KeyCode::Unknown, KeyCode::Unknown, MouseButton::Count, GamepadButton::Count, true, GamepadAxis::RightY});

    FERN_LOG_INFO("Input", "Input manager initialized with default actions");
}

void InputManager::Update() {
    // Clear pressed/released states
    current_state_.keys_pressed.fill(false);
    current_state_.keys_released.fill(false);
    current_state_.mouse_pressed.fill(false);
    current_state_.mouse_released.fill(false);
    current_state_.gp_pressed.fill(false);
    current_state_.gp_released.fill(false);
    current_state_.mouse_delta_x = 0.0f;
    current_state_.mouse_delta_y = 0.0f;
    current_state_.mouse_wheel_x = 0.0f;
    current_state_.mouse_wheel_y = 0.0f;
    current_state_.text_input.clear();

    // Poll SDL events
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        ProcessSDLEvent(event);
    }

    // Update gamepad state (simplified - SDL3 gamepad API varies by version)
    current_state_.gamepad_connected = false;
    current_state_.gp_down.fill(false);
    current_state_.gp_pressed.fill(false);
    current_state_.gp_released.fill(false);
    current_state_.gp_axes.fill(0.0f);
    // TODO: Implement proper SDL3 gamepad support when API stabilizes

    // Swap states
    previous_state_ = current_state_;
}

void InputManager::ProcessSDLEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_KEY_DOWN: {
            auto scancode = event.key.scancode;
            if (scancode < static_cast<usize>(KeyCode::Count)) {
                KeyCode key = static_cast<KeyCode>(scancode);
                bool was_down = current_state_.keys_down[static_cast<usize>(key)];
                current_state_.keys_down[static_cast<usize>(key)] = true;
                current_state_.keys_pressed[static_cast<usize>(key)] = !was_down;
            }
            break;
        }
        case SDL_EVENT_KEY_UP: {
            auto scancode = event.key.scancode;
            if (scancode < static_cast<usize>(KeyCode::Count)) {
                KeyCode key = static_cast<KeyCode>(scancode);
                current_state_.keys_down[static_cast<usize>(key)] = false;
                current_state_.keys_released[static_cast<usize>(key)] = true;
            }
            break;
        }
        case SDL_EVENT_MOUSE_MOTION: {
            current_state_.mouse_delta_x = event.motion.xrel;
            current_state_.mouse_delta_y = event.motion.yrel;
            current_state_.mouse_x = event.motion.x;
            current_state_.mouse_y = event.motion.y;
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            auto btn = event.button.button;
            if (btn < static_cast<usize>(MouseButton::Count)) {
                MouseButton mb = static_cast<MouseButton>(btn);
                bool was_down = current_state_.mouse_down[static_cast<usize>(mb)];
                current_state_.mouse_down[static_cast<usize>(mb)] = true;
                current_state_.mouse_pressed[static_cast<usize>(mb)] = !was_down;
            }
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_UP: {
            auto btn = event.button.button;
            if (btn < static_cast<usize>(MouseButton::Count)) {
                MouseButton mb = static_cast<MouseButton>(btn);
                current_state_.mouse_down[static_cast<usize>(mb)] = false;
                current_state_.mouse_released[static_cast<usize>(mb)] = true;
            }
            break;
        }
        case SDL_EVENT_MOUSE_WHEEL: {
            current_state_.mouse_wheel_x = event.wheel.x;
            current_state_.mouse_wheel_y = event.wheel.y;
            break;
        }
        case SDL_EVENT_TEXT_INPUT: {
            current_state_.text_input = event.text.text;
            break;
        }
        case SDL_EVENT_GAMEPAD_ADDED: {
            SDL_OpenGamepad(event.gdevice.which);
            break;
        }
        case SDL_EVENT_GAMEPAD_REMOVED: {
            // Handled in Update()
            break;
        }
        default:
            break;
    }
}

void InputManager::RegisterAction(const InputAction& action) {
    actions_[action.name] = action;
}

bool InputManager::IsActionTriggered(std::string_view name) const {
    auto it = actions_.find(std::string(name));
    return it != actions_.end() && it->second.IsTriggered(current_state_);
}

f32 InputManager::GetActionAxis(std::string_view name) const {
    auto it = actions_.find(std::string(name));
    return it != actions_.end() ? it->second.GetAxisValue(current_state_) : 0.0f;
}

const InputAction* InputManager::GetAction(std::string_view name) const {
    auto it = actions_.find(std::string(name));
    return it != actions_.end() ? &it->second : nullptr;
}

void InputManager::SetTextInputActive(bool active) {
    if (active != text_input_active_) {
        text_input_active_ = active;
        if (active) {
            SDL_StartTextInput(static_cast<SDL_Window*>(sdl_window_));
        } else {
            SDL_StopTextInput(static_cast<SDL_Window*>(sdl_window_));
        }
    }
}

void InputManager::SetMouseGrab(bool grabbed) {
    if (sdl_window_) {
        SDL_SetWindowMouseGrab(static_cast<SDL_Window*>(sdl_window_), grabbed);
        SDL_SetWindowRelativeMouseMode(static_cast<SDL_Window*>(sdl_window_), grabbed);
    }
}

void InputManager::SetMouseVisible(bool visible) {
    if (visible) {
        SDL_ShowCursor();
    } else {
        SDL_HideCursor();
    }
}

void InputManager::WarpMouse(f32 x, f32 y) {
    if (sdl_window_) {
        SDL_WarpMouseInWindow(static_cast<SDL_Window*>(sdl_window_), x, y);
    }
}

} // namespace fern