#include "render/display.hpp"

#include <GLFW/glfw3.h>

#include <cmath>
#include <cstdio>

namespace kawa {

void* Display::proc_address_func() {
  return (void*)&glfwGetProcAddress;
}

namespace {

Optional<InputKey> map_key(int key) {
  switch (key) {
    case GLFW_KEY_0:
      return InputKey::N0;
    case GLFW_KEY_1:
      return InputKey::N1;
    case GLFW_KEY_2:
      return InputKey::N2;
    case GLFW_KEY_3:
      return InputKey::N3;
    case GLFW_KEY_4:
      return InputKey::N4;
    case GLFW_KEY_5:
      return InputKey::N5;
    case GLFW_KEY_6:
      return InputKey::N6;
    case GLFW_KEY_7:
      return InputKey::N7;
    case GLFW_KEY_8:
      return InputKey::N8;
    case GLFW_KEY_9:
      return InputKey::N9;
    case GLFW_KEY_A:
      return InputKey::A;
    case GLFW_KEY_B:
      return InputKey::B;
    case GLFW_KEY_C:
      return InputKey::C;
    case GLFW_KEY_D:
      return InputKey::D;
    case GLFW_KEY_E:
      return InputKey::E;
    case GLFW_KEY_F:
      return InputKey::F;
    case GLFW_KEY_G:
      return InputKey::G;
    case GLFW_KEY_H:
      return InputKey::H;
    case GLFW_KEY_I:
      return InputKey::I;
    case GLFW_KEY_J:
      return InputKey::J;
    case GLFW_KEY_K:
      return InputKey::K;
    case GLFW_KEY_L:
      return InputKey::L;
    case GLFW_KEY_M:
      return InputKey::M;
    case GLFW_KEY_N:
      return InputKey::N;
    case GLFW_KEY_O:
      return InputKey::O;
    case GLFW_KEY_P:
      return InputKey::P;
    case GLFW_KEY_Q:
      return InputKey::Q;
    case GLFW_KEY_R:
      return InputKey::R;
    case GLFW_KEY_S:
      return InputKey::S;
    case GLFW_KEY_T:
      return InputKey::T;
    case GLFW_KEY_U:
      return InputKey::U;
    case GLFW_KEY_V:
      return InputKey::V;
    case GLFW_KEY_W:
      return InputKey::W;
    case GLFW_KEY_X:
      return InputKey::X;
    case GLFW_KEY_Y:
      return InputKey::Y;
    case GLFW_KEY_Z:
      return InputKey::Z;
    case GLFW_KEY_ESCAPE:
      return InputKey::Escape;
    case GLFW_KEY_ENTER:
      return InputKey::Return;
    case GLFW_KEY_BACKSPACE:
      return InputKey::Back;
    case GLFW_KEY_TAB:
      return InputKey::Tab;
    case GLFW_KEY_SPACE:
      return InputKey::Space;
    case GLFW_KEY_MINUS:
      return InputKey::Minus;
    case GLFW_KEY_EQUAL:
      return InputKey::Equals;
    case GLFW_KEY_LEFT_BRACKET:
      return InputKey::LBracket;
    case GLFW_KEY_RIGHT_BRACKET:
      return InputKey::RBracket;
    case GLFW_KEY_BACKSLASH:
      return InputKey::Backslash;
    case GLFW_KEY_SEMICOLON:
      return InputKey::Semicolon;
    case GLFW_KEY_APOSTROPHE:
      return InputKey::Apostrophe;
    case GLFW_KEY_GRAVE_ACCENT:
      return InputKey::Grave;
    case GLFW_KEY_COMMA:
      return InputKey::Comma;
    case GLFW_KEY_PERIOD:
      return InputKey::Period;
    case GLFW_KEY_SLASH:
      return InputKey::Slash;
    case GLFW_KEY_LEFT_SHIFT:
      return InputKey::LShift;
    case GLFW_KEY_RIGHT_SHIFT:
      return InputKey::RShift;
    case GLFW_KEY_LEFT_CONTROL:
      return InputKey::LCtrl;
    case GLFW_KEY_LEFT_ALT:
      return InputKey::LMenu;
    case GLFW_KEY_CAPS_LOCK:
      return InputKey::Capital;
    case GLFW_KEY_F1:
      return InputKey::F1;
    case GLFW_KEY_F2:
      return InputKey::F2;
    case GLFW_KEY_F3:
      return InputKey::F3;
    case GLFW_KEY_F4:
      return InputKey::F4;
    case GLFW_KEY_F5:
      return InputKey::F5;
    case GLFW_KEY_F6:
      return InputKey::F6;
    case GLFW_KEY_F7:
      return InputKey::F7;
    case GLFW_KEY_F8:
      return InputKey::F8;
    case GLFW_KEY_F9:
      return InputKey::F9;
    case GLFW_KEY_F10:
      return InputKey::F10;
    case GLFW_KEY_F11:
      return InputKey::F11;
    case GLFW_KEY_F12:
      return InputKey::F12;
    case GLFW_KEY_UP:
      return InputKey::Up;
    case GLFW_KEY_LEFT:
      return InputKey::Left;
    case GLFW_KEY_RIGHT:
      return InputKey::Right;
    case GLFW_KEY_DOWN:
      return InputKey::Down;
    default:
      return nullopt;
  }
}

Optional<MouseButton> map_button(int button) {
  switch (button) {
    case GLFW_MOUSE_BUTTON_LEFT:
      return MouseButton::Left;
    case GLFW_MOUSE_BUTTON_RIGHT:
      return MouseButton::Right;
    case GLFW_MOUSE_BUTTON_MIDDLE:
      return MouseButton::Middle;
    default:
      return nullopt;
  }
}

} // namespace

Display::Display() {
  if (!glfwInit()) {
    const char* err;
    glfwGetError(&err);
    fprintf(stderr, "Failed to initialize GLFW: %s\n", err);
    kawa_panic("Failed to initialize GLFW");
  }

  auto monitor = glfwGetPrimaryMonitor();
  if (!monitor) {
    return;
  }
  auto mode = glfwGetVideoMode(monitor);
  if (!mode) {
    return;
  }
  _mode.width = mode->width;
  _mode.height = mode->height;
  _mode.freq = mode->refreshRate;
  _mode.bpp = mode->redBits + mode->greenBits + mode->blueBits;
}

Display::~Display() {
  destroy();
  glfwTerminate();
}

void Display::init(const char* title, const DisplayMode& mode, bool fullscreen,
                   IDisplayListener* listener) {
  if (_handle) {
    return;
  }
  _listener = listener;
  _handle = glfwCreateWindow(mode.width, mode.height, title, nullptr, nullptr);
  if (!_handle) {
    const char* err;
    glfwGetError(&err);
    fprintf(stderr, "Failed to create GLFW window: %s\n", err);
    kawa_panic("Failed to create GLFW window");
  }

  auto* win = (GLFWwindow*)_handle;
  glfwMakeContextCurrent(win);
  // RenderContext::initialize((void*)glfwGetProcAddress);

  if (fullscreen && mode.can_fullscreen) {
    glfwSetWindowMonitor(win, glfwGetPrimaryMonitor(), 0, 0, mode.width, mode.height, mode.freq);
  }

  glfwSetWindowUserPointer(win, this);
  glfwSetFramebufferSizeCallback(
    win, +[](GLFWwindow* w, int width, int height) {
      auto& self = *static_cast<Display*>(glfwGetWindowUserPointer(w));
      if (self._listener) {
        self._listener->on_fb_resize(width, height);
      }
    });

  glfwSetMouseButtonCallback(
    win, +[](GLFWwindow* w, int button, int action, int mods) {
      KAWA_UNUSED(mods);
      if (auto butt = map_button(button)) {
        auto& self = *static_cast<Display*>(glfwGetWindowUserPointer(w));
        if (self._listener) {
          self._listener->on_mouse_button(*butt, action == GLFW_PRESS);
        }
      }
    });

  glfwSetCursorPosCallback(
    win, +[](GLFWwindow* w, double xpos, double ypos) {
      auto& self = *static_cast<Display*>(glfwGetWindowUserPointer(w));
      if (self._listener) {
        self._listener->on_cursor_pos(xpos, ypos);
      }
    });

  glfwSetScrollCallback(
    win, +[](GLFWwindow* w, double xoffset, double yoffset) {
      KAWA_UNUSED(xoffset);
      auto& self = *static_cast<Display*>(glfwGetWindowUserPointer(w));
      if (self._listener) {
        self._listener->on_scroll(yoffset);
      }
    });

  glfwSetKeyCallback(
    win, +[](GLFWwindow* w, int key, int scancode, int action, int mods) {
      KAWA_UNUSED(scancode);
      KAWA_UNUSED(mods);
      if (auto k = map_key(key)) {
        auto& self = *static_cast<Display*>(glfwGetWindowUserPointer(w));
        if (self._listener) {
          self._listener->on_key(*k, action != GLFW_RELEASE, action == GLFW_REPEAT);
        }
      }
    });

  glfwSetCharCallback(
    win, +[](GLFWwindow* w, unsigned int codepoint) {
      auto& self = *static_cast<Display*>(glfwGetWindowUserPointer(w));
      if (self._listener) {
        self._listener->on_char(codepoint);
      }
    });
}

void Display::destroy() {
  if (_handle) {
    glfwDestroyWindow((GLFWwindow*)_handle);
    _handle = nullptr;
  }
}

void Display::poll_events() {
  if (!_handle) {
    return;
  }
  glfwPollEvents();

  if (!_listener) {
    return;
  }

  if (!glfwJoystickPresent(GLFW_JOYSTICK_1) || !glfwJoystickIsGamepad(GLFW_JOYSTICK_1)) {
    if (_gamepad_connected) {
      for (u32 i = 0; i < GAMEPAD_BUTTON_COUNT; ++i) {
        _gamepad_buttons[i] = false;
        _listener->on_gamepad_button(static_cast<GamepadButton>(i), false);
      }
      for (u32 i = 0; i < GAMEPAD_AXIS_COUNT; ++i) {
        _gamepad_buttons[i] = 0.f;
        _listener->on_gamepad_axis(static_cast<GamepadAxis>(i), 0.f);
      }
    }
    _gamepad_connected = false;
    return;
  }

  GLFWgamepadstate state;
  if (!glfwGetGamepadState(GLFW_JOYSTICK_1, &state)) {
    return;
  }

  if (!_gamepad_connected) {
    _gamepad_connected = true;
    for (size_t i = 0; i < _gamepad_buttons.size(); ++i) {
      _gamepad_buttons[i] = state.buttons[i] == GLFW_PRESS;
    }
    for (size_t i = 0; i < _gamepad_axes.size(); ++i) {
      _gamepad_axes[i] = state.axes[i];
    }
    return;
  }

  for (size_t i = 0; i < _gamepad_buttons.size(); ++i) {
    const bool pressed = state.buttons[i] == GLFW_PRESS;
    if (pressed != _gamepad_buttons[i]) {
      _gamepad_buttons[i] = pressed;
      _listener->on_gamepad_button(static_cast<GamepadButton>(i), pressed);
    }
  }

  for (size_t i = 0; i < _gamepad_axes.size(); ++i) {
    f32 value = state.axes[i];
    if (i == static_cast<size_t>(GamepadAxis::LeftTrigger) ||
        i == static_cast<size_t>(GamepadAxis::RightTrigger)) {
      value = ran::clamp((value + 1.f) * 0.5f, 0.f, 1.f);
    }
    if (ran::abs(value - _gamepad_axes[i]) > 0.001f) {
      _gamepad_axes[i] = value;
      _listener->on_gamepad_axis(static_cast<GamepadAxis>(i), value);
    }
  }
}

void Display::swap_buffers() {
  if (!_handle) {
    return;
  }
  glfwSwapBuffers((GLFWwindow*)_handle);
}

void Display::set_swap_interval(i32 interval) {
  glfwSwapInterval(interval);
}

bool Display::is_active() const {
  return _handle ? glfwGetWindowAttrib((GLFWwindow*)_handle, GLFW_FOCUSED) : false;
}

void Display::close() {
  if (_handle) {
    glfwSetWindowShouldClose((GLFWwindow*)_handle, 1);
  }
}

bool Display::should_close() const {
  return _handle ? glfwWindowShouldClose((GLFWwindow*)_handle) : true;
}

std::pair<i32, i32> Display::fb_size() const {
  int w = 0, h = 0;
  if (_handle) {
    glfwGetFramebufferSize((GLFWwindow*)_handle, &w, &h);
  }
  return {w, h};
}

void Display::set_grabbed(bool grabbed) {
  if (!_handle) {
    return;
  }
  _grabbed = grabbed;
  glfwSetInputMode((GLFWwindow*)_handle, GLFW_CURSOR,
                   grabbed ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

bool Display::is_grabbed() const {
  if (!_handle) {
    return false;
  }
  return glfwGetInputMode((GLFWwindow*)_handle, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
}

} // namespace kawa
