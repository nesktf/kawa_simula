#pragma once

#include "render/display.hpp"

namespace kawa {

enum class InputAction : u8 {
  Up = 0,
  Down,
  Left,
  Right,
  Shoot,
  Bomb,
  Focus,
  Confirm,
  Cancel,
  Pause,
  Skip,
};

constexpr size_t INPUT_ACTION_COUNT = static_cast<size_t>(InputAction::Skip) + 1;

class InputManager {
public:
  struct ButtonState {
    bool down = false;
    bool just_pressed = false;
    bool just_released = false;
  };

  struct InputState {
  public:
    bool down(InputAction action) const noexcept {
      return actions[static_cast<size_t>(action)].down;
    }

    bool just_pressed(InputAction action) const noexcept {
      return actions[static_cast<size_t>(action)].just_pressed;
    }

    bool just_released(InputAction action) const noexcept {
      return actions[static_cast<size_t>(action)].just_released;
    }

  public:
    Array<ButtonState, INPUT_ACTION_COUNT> actions{};
    Vec2f32 move{};
  };

public:
  InputManager();

public:
  void on_key(InputKey key, bool pressed, bool repeat = false);
  void on_mouse_button(MouseButton button, bool pressed);
  void on_gamepad_button(GamepadButton button, bool pressed);
  void on_gamepad_axis(GamepadAxis axis, f32 value);

public:
  void process_input();
  void reset();

  const InputState& state() const noexcept { return _state; }

private:
  Array<bool, INPUT_KEY_COUNT> _keys{};
  Array<bool, GAMEPAD_BUTTON_COUNT> _gamepad_buttons{};
  Array<f32, GAMEPAD_AXIS_COUNT> _gamepad_axes{};
  Array<bool, MOUSE_BUTTON_COUNT> _mouse_buttons{};
  InputState _state{};
};

} // namespace kawa
