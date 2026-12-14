#include <catch2/catch_test_macros.hpp>

#include "input/input_manager.hpp"

using namespace kawa;

TEST_CASE("InputManager latches keyboard action edges", "[input]") {
  InputManager input;

  input.on_key(InputKey::Z, true);
  input.process_input();
  CHECK(input.state().down(InputAction::Shoot));
  CHECK(input.state().just_pressed(InputAction::Shoot));
  CHECK_FALSE(input.state().just_released(InputAction::Shoot));

  input.process_input();
  CHECK(input.state().down(InputAction::Shoot));
  CHECK_FALSE(input.state().just_pressed(InputAction::Shoot));

  input.on_key(InputKey::Z, false);
  input.process_input();
  CHECK_FALSE(input.state().down(InputAction::Shoot));
  CHECK(input.state().just_released(InputAction::Shoot));
}

TEST_CASE("InputManager maps gamepad buttons and left stick", "[input]") {
  InputManager input;

  input.on_gamepad_button(GamepadButton::A, true);
  input.on_gamepad_button(GamepadButton::DPadRight, true);
  input.on_gamepad_axis(GamepadAxis::LeftY, -1.f);
  input.process_input();

  CHECK(input.state().down(InputAction::Shoot));
  CHECK(input.state().down(InputAction::Confirm));
  CHECK(input.state().down(InputAction::Right));
  CHECK(input.state().down(InputAction::Up));
  CHECK(input.state().move.x == 1.f);
  CHECK(input.state().move.y == -1.f);

  input.on_gamepad_button(GamepadButton::A, false);
  input.on_gamepad_axis(GamepadAxis::LeftY, 0.f);
  input.process_input();
  CHECK_FALSE(input.state().down(InputAction::Shoot));
  CHECK(input.state().just_released(InputAction::Shoot));
  CHECK_FALSE(input.state().down(InputAction::Up));
}

TEST_CASE("InputManager combines keyboard and gamepad focus", "[input]") {
  InputManager input;

  input.on_key(InputKey::LShift, true);
  input.process_input();
  CHECK(input.state().down(InputAction::Focus));

  input.on_key(InputKey::LShift, false);
  input.on_gamepad_button(GamepadButton::LB, true);
  input.process_input();
  CHECK(input.state().down(InputAction::Focus));
  CHECK_FALSE(input.state().just_pressed(InputAction::Focus));

  input.reset();
  input.process_input();
  CHECK_FALSE(input.state().down(InputAction::Focus));
}
