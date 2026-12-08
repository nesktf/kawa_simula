#include "render/display.hpp"

#include <GLFW/glfw3.h>

#include <cstdio>

namespace kawa {

void* Display::proc_address_func() {
  return (void*)&glfwGetProcAddress;
}

namespace {

InputKey map_key(int key) {
  switch (key) {
    case GLFW_KEY_0:
      return InputKey::KEY_0;
    case GLFW_KEY_1:
      return InputKey::KEY_1;
    case GLFW_KEY_2:
      return InputKey::KEY_2;
    case GLFW_KEY_3:
      return InputKey::KEY_3;
    case GLFW_KEY_4:
      return InputKey::KEY_4;
    case GLFW_KEY_5:
      return InputKey::KEY_5;
    case GLFW_KEY_6:
      return InputKey::KEY_6;
    case GLFW_KEY_7:
      return InputKey::KEY_7;
    case GLFW_KEY_8:
      return InputKey::KEY_8;
    case GLFW_KEY_9:
      return InputKey::KEY_9;
    case GLFW_KEY_A:
      return InputKey::KEY_A;
    case GLFW_KEY_B:
      return InputKey::KEY_B;
    case GLFW_KEY_C:
      return InputKey::KEY_C;
    case GLFW_KEY_D:
      return InputKey::KEY_D;
    case GLFW_KEY_E:
      return InputKey::KEY_E;
    case GLFW_KEY_F:
      return InputKey::KEY_F;
    case GLFW_KEY_G:
      return InputKey::KEY_G;
    case GLFW_KEY_H:
      return InputKey::KEY_H;
    case GLFW_KEY_I:
      return InputKey::KEY_I;
    case GLFW_KEY_J:
      return InputKey::KEY_J;
    case GLFW_KEY_K:
      return InputKey::KEY_K;
    case GLFW_KEY_L:
      return InputKey::KEY_L;
    case GLFW_KEY_M:
      return InputKey::KEY_M;
    case GLFW_KEY_N:
      return InputKey::KEY_N;
    case GLFW_KEY_O:
      return InputKey::KEY_O;
    case GLFW_KEY_P:
      return InputKey::KEY_P;
    case GLFW_KEY_Q:
      return InputKey::KEY_Q;
    case GLFW_KEY_R:
      return InputKey::KEY_R;
    case GLFW_KEY_S:
      return InputKey::KEY_S;
    case GLFW_KEY_T:
      return InputKey::KEY_T;
    case GLFW_KEY_U:
      return InputKey::KEY_U;
    case GLFW_KEY_V:
      return InputKey::KEY_V;
    case GLFW_KEY_W:
      return InputKey::KEY_W;
    case GLFW_KEY_X:
      return InputKey::KEY_X;
    case GLFW_KEY_Y:
      return InputKey::KEY_Y;
    case GLFW_KEY_Z:
      return InputKey::KEY_Z;
    case GLFW_KEY_ESCAPE:
      return InputKey::KEY_ESCAPE;
    case GLFW_KEY_ENTER:
      return InputKey::KEY_RETURN;
    case GLFW_KEY_BACKSPACE:
      return InputKey::KEY_BACK;
    case GLFW_KEY_TAB:
      return InputKey::KEY_TAB;
    case GLFW_KEY_SPACE:
      return InputKey::KEY_SPACE;
    case GLFW_KEY_MINUS:
      return InputKey::KEY_MINUS;
    case GLFW_KEY_EQUAL:
      return InputKey::KEY_EQUALS;
    case GLFW_KEY_LEFT_BRACKET:
      return InputKey::KEY_LBRACKET;
    case GLFW_KEY_RIGHT_BRACKET:
      return InputKey::KEY_RBRACKET;
    case GLFW_KEY_BACKSLASH:
      return InputKey::KEY_BACKSLASH;
    case GLFW_KEY_SEMICOLON:
      return InputKey::KEY_SEMICOLON;
    case GLFW_KEY_APOSTROPHE:
      return InputKey::KEY_APOSTROPHE;
    case GLFW_KEY_GRAVE_ACCENT:
      return InputKey::KEY_GRAVE;
    case GLFW_KEY_COMMA:
      return InputKey::KEY_COMMA;
    case GLFW_KEY_PERIOD:
      return InputKey::KEY_PERIOD;
    case GLFW_KEY_SLASH:
      return InputKey::KEY_SLASH;
    case GLFW_KEY_LEFT_SHIFT:
      return InputKey::KEY_LSHIFT;
    case GLFW_KEY_RIGHT_SHIFT:
      return InputKey::KEY_RSHIFT;
    case GLFW_KEY_LEFT_CONTROL:
      return InputKey::KEY_LCONTROL;
    case GLFW_KEY_LEFT_ALT:
      return InputKey::KEY_LMENU;
    case GLFW_KEY_CAPS_LOCK:
      return InputKey::KEY_CAPITAL;
    case GLFW_KEY_F1:
      return InputKey::KEY_F1;
    case GLFW_KEY_F2:
      return InputKey::KEY_F2;
    case GLFW_KEY_F3:
      return InputKey::KEY_F3;
    case GLFW_KEY_F4:
      return InputKey::KEY_F4;
    case GLFW_KEY_F5:
      return InputKey::KEY_F5;
    case GLFW_KEY_F6:
      return InputKey::KEY_F6;
    case GLFW_KEY_F7:
      return InputKey::KEY_F7;
    case GLFW_KEY_F8:
      return InputKey::KEY_F8;
    case GLFW_KEY_F9:
      return InputKey::KEY_F9;
    case GLFW_KEY_F10:
      return InputKey::KEY_F10;
    case GLFW_KEY_F11:
      return InputKey::KEY_F11;
    case GLFW_KEY_F12:
      return InputKey::KEY_F12;
    case GLFW_KEY_UP:
      return InputKey::KEY_UP;
    case GLFW_KEY_LEFT:
      return InputKey::KEY_LEFT;
    case GLFW_KEY_RIGHT:
      return InputKey::KEY_RIGHT;
    case GLFW_KEY_DOWN:
      return InputKey::KEY_DOWN;
    default:
      return InputKey::KEY_NONE;
  }
}

InputButton map_button(int button) {
  switch (button) {
    case GLFW_MOUSE_BUTTON_LEFT:
      return InputButton::BUTTON_LEFT;
    case GLFW_MOUSE_BUTTON_RIGHT:
      return InputButton::BUTTON_RIGHT;
    case GLFW_MOUSE_BUTTON_MIDDLE:
      return InputButton::BUTTON_MIDDLE;
    default:
      return InputButton::BUTTON_NONE;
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
      auto& self = *static_cast<Display*>(glfwGetWindowUserPointer(w));
      if (self._listener) {
        self._listener->on_mouse_button(map_button(button), action == GLFW_PRESS);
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
      auto& self = *static_cast<Display*>(glfwGetWindowUserPointer(w));
      if (self._listener) {
        self._listener->on_key(map_key(key), action != GLFW_RELEASE, action == GLFW_REPEAT);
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
