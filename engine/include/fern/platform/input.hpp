#pragma once

// Fern Engine - Input System (SDL3)

#include "fern/core/core.hpp"
#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <array>
#include <unordered_map>
#include <string>
#include <functional>

namespace fern {

// =============================================================================
// Input Definitions
// =============================================================================

enum class KeyCode : u16 {
    Unknown = 0,

    // Letters
    A = 4, B, C, D, E, F, G, H, I, J, K, L, M,
    N, O, P, Q, R, S, T, U, V, W, X, Y, Z,

    // Numbers
    Num1 = 30, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9, Num0,

    // Function keys
    F1 = 58, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,

    // Special keys
    Escape = 41,
    Backspace = 42,
    Tab = 43,
    Space = 44,
    Enter = 40,
    Minus = 45,
    Equals = 46,
    LeftBracket = 47,
    RightBracket = 48,
    Backslash = 49,
    Semicolon = 51,
    Apostrophe = 52,
    Grave = 53,
    Comma = 54,
    Period = 55,
    Slash = 56,
    CapsLock = 57,

    // Navigation
    PrintScreen = 70,
    ScrollLock = 71,
    Pause = 72,
    Insert = 73,
    Home = 74,
    PageUp = 75,
    Delete = 76,
    End = 77,
    PageDown = 78,
    Right = 79,
    Left = 80,
    Down = 81,
    Up = 82,

    // Modifiers
    LeftControl = 224,
    LeftShift = 225,
    LeftAlt = 226,
    LeftGUI = 227, // Win/Cmd
    RightControl = 228,
    RightShift = 229,
    RightAlt = 230,
    RightGUI = 231,

    // Keypad
    KeypadNumLock = 83,
    KeypadDivide = 84,
    KeypadMultiply = 85,
    KeypadMinus = 86,
    KeypadPlus = 87,
    KeypadEnter = 88,
    Keypad1 = 89, Keypad2, Keypad3,
    Keypad4, Keypad5, Keypad6,
    Keypad7, Keypad8, Keypad9,
    Keypad0 = 98,
    KeypadPeriod = 99,

    // Additional
    Application = 101,
    Power = 102,
    KeypadEquals = 103,
    F13 = 104, F14, F15, F16, F17, F18, F19, F20, F21, F22, F23, F24,
    Execute = 128,
    Help = 129,
    Menu = 130,
    Select = 131,
    Stop = 132,
    Again = 133,
    Undo = 134,
    Cut = 135,
    Copy = 136,
    Paste = 137,
    Find = 138,
    Mute = 139,
    VolumeUp = 140,
    VolumeDown = 141,
    KeypadComma = 142,
    KeypadEqualsAS400 = 143,

    Count = 512
};

enum class MouseButton : u8 {
    Left = 0,
    Middle = 1,
    Right = 2,
    X1 = 3,
    X2 = 4,
    Count = 5
};

enum class GamepadButton : u16 {
    South = 0,      // A / Cross
    East = 1,       // B / Circle
    West = 2,       // X / Square
    North = 3,      // Y / Triangle
    Back = 4,
    Guide = 5,
    Start = 6,
    LeftStick = 7,
    RightStick = 8,
    LeftShoulder = 9,
    RightShoulder = 10,
    DPUp = 11,
    DPDown = 12,
    DPLeft = 13,
    DPRight = 14,
    Count = 15
};

enum class GamepadAxis : u8 {
    LeftX = 0,
    LeftY = 1,
    RightX = 2,
    RightY = 3,
    LeftTrigger = 4,
    RightTrigger = 5,
    Count = 6
};

// =============================================================================
// Input State
// =============================================================================

struct InputState {
    // Keyboard
    std::array<bool, static_cast<usize>(KeyCode::Count)> keys_down{};
    std::array<bool, static_cast<usize>(KeyCode::Count)> keys_pressed{};
    std::array<bool, static_cast<usize>(KeyCode::Count)> keys_released{};

    // Mouse
    std::array<bool, static_cast<usize>(MouseButton::Count)> mouse_down{};
    std::array<bool, static_cast<usize>(MouseButton::Count)> mouse_pressed{};
    std::array<bool, static_cast<usize>(MouseButton::Count)> mouse_released{};
    f32 mouse_x = 0.0f;
    f32 mouse_y = 0.0f;
    f32 mouse_delta_x = 0.0f;
    f32 mouse_delta_y = 0.0f;
    f32 mouse_wheel_x = 0.0f;
    f32 mouse_wheel_y = 0.0f;

    // Gamepad (first connected)
    bool gamepad_connected = false;
    std::array<bool, static_cast<usize>(GamepadButton::Count)> gp_down{};
    std::array<bool, static_cast<usize>(GamepadButton::Count)> gp_pressed{};
    std::array<bool, static_cast<usize>(GamepadButton::Count)> gp_released{};
    std::array<f32, static_cast<usize>(GamepadAxis::Count)> gp_axes{};
    f32 gp_deadzone = 0.15f;

    // Text input
    std::string text_input;

    // Helpers
    bool IsKeyDown(KeyCode key) const { return keys_down[static_cast<usize>(key)]; }
    bool IsKeyPressed(KeyCode key) const { return keys_pressed[static_cast<usize>(key)]; }
    bool IsKeyReleased(KeyCode key) const { return keys_released[static_cast<usize>(key)]; }

    bool IsMouseDown(MouseButton btn) const { return mouse_down[static_cast<usize>(btn)]; }
    bool IsMousePressed(MouseButton btn) const { return mouse_pressed[static_cast<usize>(btn)]; }
    bool IsMouseReleased(MouseButton btn) const { return mouse_released[static_cast<usize>(btn)]; }

    // Mouse position as vec2
    glm::vec2 GetMousePos() const { return {mouse_x, mouse_y}; }

    bool IsGamepadDown(GamepadButton btn) const { return gp_down[static_cast<usize>(btn)]; }
    bool IsGamepadPressed(GamepadButton btn) const { return gp_pressed[static_cast<usize>(btn)]; }
    bool IsGamepadReleased(GamepadButton btn) const { return gp_released[static_cast<usize>(btn)]; }
    f32 GetGamepadAxis(GamepadAxis axis) const {
        f32 v = gp_axes[static_cast<usize>(axis)];
        return (std::abs(v) < gp_deadzone) ? 0.0f : v;
    }
};

// =============================================================================
// Input Actions (Abstract Actions for Remapping)
// =============================================================================

struct InputAction {
    std::string name;
    std::string description;
    KeyCode keyboard_primary = KeyCode::Unknown;
    KeyCode keyboard_secondary = KeyCode::Unknown;
    MouseButton mouse_button = MouseButton::Count;
    GamepadButton gamepad_button = GamepadButton::Count;
    bool is_axis = false;
    GamepadAxis gamepad_axis = GamepadAxis::Count;
    f32 axis_threshold = 0.5f;

    bool IsTriggered(const InputState& state) const;
    f32 GetAxisValue(const InputState& state) const;
};

class InputManager {
public:
    InputManager() = default;

    // Initialize with SDL window
    void Initialize(void* sdl_window);

    // Update (call once per frame after PollEvents)
    void Update();

    // Get current state
    const InputState& GetState() const { return current_state_; }

    // Action mapping
    void RegisterAction(const InputAction& action);
    bool IsActionTriggered(std::string_view name) const;
    f32 GetActionAxis(std::string_view name) const;
    const InputAction* GetAction(std::string_view name) const;

    // Text input
    void SetTextInputActive(bool active);
    bool IsTextInputActive() const { return text_input_active_; }
    const std::string& GetTextInput() const { return current_state_.text_input; }

    // Mouse
    void SetMouseGrab(bool grabbed);
    void SetMouseVisible(bool visible);
    void WarpMouse(f32 x, f32 y);

    // Gamepad
    void SetGamepadDeadzone(f32 deadzone) { current_state_.gp_deadzone = deadzone; }

private:
    InputState current_state_;
    InputState previous_state_;
    std::unordered_map<std::string, InputAction> actions_;
    void* sdl_window_ = nullptr;
    bool text_input_active_ = false;

    void ProcessSDLEvent(const SDL_Event& event);
};

} // namespace fern