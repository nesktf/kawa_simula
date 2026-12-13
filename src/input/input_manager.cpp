#include "input/input_manager.hpp"

namespace kawa {

InputManager::InputManager() = default;

void InputManager::on_key(InputKey key, bool pressed, bool repeat) {
  KAWA_UNUSED(repeat);
  const auto idx = static_cast<u32>(key);
  kawa_assert(idx < _keys.size());
  _keys[idx] = pressed;
}

void InputManager::on_mouse_button(MouseButton button, bool pressed) {
  const auto idx = static_cast<u32>(button);
  kawa_assert(idx < _mouse_buttons.size());
  _mouse_buttons[idx] = pressed;
}

void InputManager::on_gamepad_button(GamepadButton button, bool pressed) {
  const auto idx = static_cast<u32>(button);
  kawa_assert(idx < _gamepad_buttons.size());
  _gamepad_buttons[idx] = pressed;
}

void InputManager::on_gamepad_axis(GamepadAxis axis, f32 value) {
  const auto idx = static_cast<u32>(axis);
  kawa_assert(idx < _gamepad_axes.size());
  _gamepad_axes[idx] = value;
}

void InputManager::process_input() {
  // TODO: add button layout configs
  Array<bool, INPUT_ACTION_COUNT> now{};

  const auto action_idx = [](InputAction action) -> u8 {
    return static_cast<u8>(action);
  };

  const auto set_action = [&](InputAction action, bool flag) {
    const auto idx = action_idx(action);
    now[idx] = now[idx] || flag;
  };

  const auto bind_key = [&](InputAction action, InputKey key) {
    set_action(action, _keys[static_cast<u32>(key)]);
  };

  bind_key(InputAction::Up, InputKey::W);
  bind_key(InputAction::Up, InputKey::Up);
  bind_key(InputAction::Down, InputKey::S);
  bind_key(InputAction::Down, InputKey::Down);
  bind_key(InputAction::Left, InputKey::A);
  bind_key(InputAction::Left, InputKey::Left);
  bind_key(InputAction::Right, InputKey::D);
  bind_key(InputAction::Right, InputKey::Right);
  bind_key(InputAction::Shoot, InputKey::Z);
  bind_key(InputAction::Bomb, InputKey::X);
  bind_key(InputAction::Focus, InputKey::LShift);
  bind_key(InputAction::Focus, InputKey::RShift);
  bind_key(InputAction::Confirm, InputKey::Return);
  bind_key(InputAction::Cancel, InputKey::Escape);
  bind_key(InputAction::Pause, InputKey::Escape);
  bind_key(InputAction::Skip, InputKey::LCtrl);

  const auto bind_pad = [&](InputAction action, GamepadButton button) {
    set_action(action, _gamepad_buttons[static_cast<u32>(button)]);
  };

  bind_pad(InputAction::Up, GamepadButton::DPadUp);
  bind_pad(InputAction::Down, GamepadButton::DPadDown);
  bind_pad(InputAction::Left, GamepadButton::DPadLeft);
  bind_pad(InputAction::Right, GamepadButton::DPadRight);
  bind_pad(InputAction::Shoot, GamepadButton::A);
  bind_pad(InputAction::Bomb, GamepadButton::B);
  bind_pad(InputAction::Focus, GamepadButton::LB);
  bind_pad(InputAction::Confirm, GamepadButton::A);
  bind_pad(InputAction::Cancel, GamepadButton::B);
  bind_pad(InputAction::Pause, GamepadButton::Start);
  bind_pad(InputAction::Skip, GamepadButton::Back);

  static constexpr f32 AXIS_THRESHOLD = 0.5f;
  const f32 lx = _gamepad_axes[static_cast<u32>(GamepadAxis::LeftX)];
  const f32 ly = _gamepad_axes[static_cast<u32>(GamepadAxis::LeftY)];
  if (lx <= -AXIS_THRESHOLD) {
    now[action_idx(InputAction::Left)] = true;
  }
  if (lx >= AXIS_THRESHOLD) {
    now[action_idx(InputAction::Right)] = true;
  }
  if (ly <= -AXIS_THRESHOLD) {
    now[action_idx(InputAction::Up)] = true;
  }
  if (ly >= AXIS_THRESHOLD) {
    now[action_idx(InputAction::Down)] = true;
  }

  // add mouse controls just because
  set_action(InputAction::Shoot, _mouse_buttons[0]);
  set_action(InputAction::Bomb, _mouse_buttons[1]);

  for (size_t i = 0; i < INPUT_ACTION_COUNT; ++i) {
    const bool was_down = _state.actions[i].down;
    const bool down = now[i];
    _state.actions[i].down = down;
    _state.actions[i].just_pressed = down && !was_down;
    _state.actions[i].just_released = !down && was_down;
  }

  _state.move.x = static_cast<f32>(_state.down(InputAction::Right)) -
                  static_cast<f32>(_state.down(InputAction::Left));
  _state.move.y = static_cast<f32>(_state.down(InputAction::Down)) -
                  static_cast<f32>(_state.down(InputAction::Up));
}

void InputManager::reset() {
  _keys.fill(false);
  _gamepad_buttons.fill(false);
  _gamepad_axes.fill(0.f);
  _mouse_buttons.fill(false);
  _state = {};
}

} // namespace kawa
