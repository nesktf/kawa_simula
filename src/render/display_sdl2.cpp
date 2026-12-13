#include "render/display.hpp"

#include <SDL2/SDL.h>
#include <SDL2/SDL_video.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace kawa {

void* Display::proc_address_func() {
  return (void*)&SDL_GL_GetProcAddress;
}

namespace {

Optional<InputKey> map_scancode(SDL_Scancode code) {
  switch (code) {
    case SDL_SCANCODE_0:
      return InputKey::N0;
    case SDL_SCANCODE_1:
      return InputKey::N1;
    case SDL_SCANCODE_2:
      return InputKey::N2;
    case SDL_SCANCODE_3:
      return InputKey::N3;
    case SDL_SCANCODE_4:
      return InputKey::N4;
    case SDL_SCANCODE_5:
      return InputKey::N5;
    case SDL_SCANCODE_6:
      return InputKey::N6;
    case SDL_SCANCODE_7:
      return InputKey::N7;
    case SDL_SCANCODE_8:
      return InputKey::N8;
    case SDL_SCANCODE_9:
      return InputKey::N9;
    case SDL_SCANCODE_A:
      return InputKey::A;
    case SDL_SCANCODE_B:
      return InputKey::B;
    case SDL_SCANCODE_C:
      return InputKey::C;
    case SDL_SCANCODE_D:
      return InputKey::D;
    case SDL_SCANCODE_E:
      return InputKey::E;
    case SDL_SCANCODE_F:
      return InputKey::F;
    case SDL_SCANCODE_G:
      return InputKey::G;
    case SDL_SCANCODE_H:
      return InputKey::H;
    case SDL_SCANCODE_I:
      return InputKey::I;
    case SDL_SCANCODE_J:
      return InputKey::J;
    case SDL_SCANCODE_K:
      return InputKey::K;
    case SDL_SCANCODE_L:
      return InputKey::L;
    case SDL_SCANCODE_M:
      return InputKey::M;
    case SDL_SCANCODE_N:
      return InputKey::N;
    case SDL_SCANCODE_O:
      return InputKey::O;
    case SDL_SCANCODE_P:
      return InputKey::P;
    case SDL_SCANCODE_Q:
      return InputKey::Q;
    case SDL_SCANCODE_R:
      return InputKey::R;
    case SDL_SCANCODE_S:
      return InputKey::S;
    case SDL_SCANCODE_T:
      return InputKey::T;
    case SDL_SCANCODE_U:
      return InputKey::U;
    case SDL_SCANCODE_V:
      return InputKey::V;
    case SDL_SCANCODE_W:
      return InputKey::W;
    case SDL_SCANCODE_X:
      return InputKey::X;
    case SDL_SCANCODE_Y:
      return InputKey::Y;
    case SDL_SCANCODE_Z:
      return InputKey::Z;
    case SDL_SCANCODE_ESCAPE:
      return InputKey::Escape;
    case SDL_SCANCODE_RETURN:
      return InputKey::Return;
    case SDL_SCANCODE_BACKSPACE:
      return InputKey::Back;
    case SDL_SCANCODE_TAB:
      return InputKey::Tab;
    case SDL_SCANCODE_SPACE:
      return InputKey::Space;
    case SDL_SCANCODE_MINUS:
      return InputKey::Minus;
    case SDL_SCANCODE_EQUALS:
      return InputKey::Equals;
    case SDL_SCANCODE_LEFTBRACKET:
      return InputKey::LBracket;
    case SDL_SCANCODE_RIGHTBRACKET:
      return InputKey::RBracket;
    case SDL_SCANCODE_BACKSLASH:
      return InputKey::Backslash;
    case SDL_SCANCODE_SEMICOLON:
      return InputKey::Semicolon;
    case SDL_SCANCODE_APOSTROPHE:
      return InputKey::Apostrophe;
    case SDL_SCANCODE_GRAVE:
      return InputKey::Grave;
    case SDL_SCANCODE_COMMA:
      return InputKey::Comma;
    case SDL_SCANCODE_PERIOD:
      return InputKey::Period;
    case SDL_SCANCODE_SLASH:
      return InputKey::Slash;
    case SDL_SCANCODE_LSHIFT:
      return InputKey::LShift;
    case SDL_SCANCODE_RSHIFT:
      return InputKey::RShift;
    case SDL_SCANCODE_LCTRL:
      return InputKey::LCtrl;
    case SDL_SCANCODE_LALT:
      return InputKey::LMenu;
    case SDL_SCANCODE_CAPSLOCK:
      return InputKey::Capital;
    case SDL_SCANCODE_F1:
      return InputKey::F1;
    case SDL_SCANCODE_F2:
      return InputKey::F2;
    case SDL_SCANCODE_F3:
      return InputKey::F3;
    case SDL_SCANCODE_F4:
      return InputKey::F4;
    case SDL_SCANCODE_F5:
      return InputKey::F5;
    case SDL_SCANCODE_F6:
      return InputKey::F6;
    case SDL_SCANCODE_F7:
      return InputKey::F7;
    case SDL_SCANCODE_F8:
      return InputKey::F8;
    case SDL_SCANCODE_F9:
      return InputKey::F9;
    case SDL_SCANCODE_F10:
      return InputKey::F10;
    case SDL_SCANCODE_F11:
      return InputKey::F11;
    case SDL_SCANCODE_F12:
      return InputKey::F12;
    case SDL_SCANCODE_UP:
      return InputKey::Up;
    case SDL_SCANCODE_LEFT:
      return InputKey::Left;
    case SDL_SCANCODE_RIGHT:
      return InputKey::Right;
    case SDL_SCANCODE_DOWN:
      return InputKey::Down;
    default:
      return nullopt;
  }
}

Optional<MouseButton> map_button(Uint8 button) {
  switch (button) {
    case SDL_BUTTON_LEFT:
      return MouseButton::Left;
    case SDL_BUTTON_RIGHT:
      return MouseButton::Right;
    case SDL_BUTTON_MIDDLE:
      return MouseButton::Middle;
    default:
      return nullopt;
  }
}

Optional<GamepadButton> map_gamepad_button(SDL_GameControllerButton button) {
  switch (button) {
    case SDL_CONTROLLER_BUTTON_A:
      return GamepadButton::A;
    case SDL_CONTROLLER_BUTTON_B:
      return GamepadButton::B;
    case SDL_CONTROLLER_BUTTON_X:
      return GamepadButton::X;
    case SDL_CONTROLLER_BUTTON_Y:
      return GamepadButton::Y;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
      return GamepadButton::LB;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
      return GamepadButton::RB;
    case SDL_CONTROLLER_BUTTON_BACK:
      return GamepadButton::Back;
    case SDL_CONTROLLER_BUTTON_START:
      return GamepadButton::Start;
    case SDL_CONTROLLER_BUTTON_GUIDE:
      return GamepadButton::Guide;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK:
      return GamepadButton::LStick;
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK:
      return GamepadButton::RStick;
    case SDL_CONTROLLER_BUTTON_DPAD_UP:
      return GamepadButton::DPadUp;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:
      return GamepadButton::DPadRight;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
      return GamepadButton::DPadDown;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:
      return GamepadButton::DPadLeft;
    default:
      return nullopt;
  }
}

Optional<GamepadAxis> map_gamepad_axis(SDL_GameControllerAxis axis) {
  switch (axis) {
    case SDL_CONTROLLER_AXIS_LEFTX:
      return GamepadAxis::LeftX;
    case SDL_CONTROLLER_AXIS_LEFTY:
      return GamepadAxis::LeftY;
    case SDL_CONTROLLER_AXIS_RIGHTX:
      return GamepadAxis::RightX;
    case SDL_CONTROLLER_AXIS_RIGHTY:
      return GamepadAxis::RightY;
    case SDL_CONTROLLER_AXIS_TRIGGERLEFT:
      return GamepadAxis::LeftTrigger;
    case SDL_CONTROLLER_AXIS_TRIGGERRIGHT:
      return GamepadAxis::RightTrigger;
    default:
      return nullopt;
  }
}

} // namespace

Display::Display() {
  SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
  SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "0");
  SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0");

  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
    fprintf(stderr, "Failed to initialize SDL2: %s\n", SDL_GetError());
    kawa_panic("Failed to initialize SDL2");
  }

  for (int i = 0; i < SDL_NumJoysticks(); ++i) {
    if (SDL_IsGameController(i)) {
      _controller = SDL_GameControllerOpen(i);
      if (_controller) {
        break;
      }
    }
  }

#ifdef __SWITCH__
  _mode.width = 1280;
  _mode.height = 720;
#endif
  SDL_DisplayMode dm;
  if (SDL_GetDesktopDisplayMode(0, &dm) == 0) {
    _mode.width = dm.w;
    _mode.height = dm.h;
    _mode.freq = dm.refresh_rate > 0 ? dm.refresh_rate : 60;
    _mode.bpp = SDL_BITSPERPIXEL(dm.format);
  }
}

Display::~Display() {
  destroy();
  SDL_Quit();
}

void Display::init(const char* title, const DisplayMode& mode, bool fullscreen,
                   IDisplayListener* listener) {
  if (_handle) {
    return;
  }
  _listener = listener;

  SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
  SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

  Uint32 flags =
    SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI;
  if (fullscreen && mode.can_fullscreen) {
    flags |= SDL_WINDOW_FULLSCREEN;
  }

  _handle = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, mode.width,
                             mode.height, flags);
  if (!_handle) {
    fprintf(stderr, "Failed to create SDL2 window: %s\n", SDL_GetError());
    kawa_panic("Failed to create SDL2 window");
  }

  _gl_context = SDL_GL_CreateContext((SDL_Window*)_handle);
  if (!_gl_context) {
    fprintf(stderr, "Failed to create SDL2 OpenGL context: %s\n", SDL_GetError());
    kawa_panic("Failed to create SDL2 OpenGL context");
  }

  SDL_GL_MakeCurrent((SDL_Window*)_handle, (SDL_GLContext)_gl_context);

  SDL_StartTextInput();
  poll_events();
}

void Display::destroy() {
  if (_controller) {
    SDL_GameControllerClose((SDL_GameController*)_controller);
    _controller = nullptr;
  }
  if (_gl_context) {
    SDL_GL_DeleteContext((SDL_GLContext)_gl_context);
    _gl_context = nullptr;
  }
  if (_handle) {
    SDL_DestroyWindow((SDL_Window*)_handle);
    _handle = nullptr;
  }
}

void Display::poll_events() {
  if (!_handle) {
    return;
  }

  auto [fb_w, fb_h] = fb_size();
  if (fb_w <= 0) {
    fb_w = _mode.width > 0 ? _mode.width : 1280;
  }
  if (fb_h <= 0) {
    fb_h = _mode.height > 0 ? _mode.height : 720;
  }

  SDL_Event ev;
  while (SDL_PollEvent(&ev)) {
    switch (ev.type) {
      case SDL_QUIT: {
        _should_close = true;
      } break;
      case SDL_WINDOWEVENT: {
        if (ev.window.event == SDL_WINDOWEVENT_RESIZED ||
            ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
            ev.window.event == SDL_WINDOWEVENT_MAXIMIZED ||
            ev.window.event == SDL_WINDOWEVENT_RESTORED) {
          int w = 0, h = 0;
          SDL_GL_GetDrawableSize((SDL_Window*)_handle, &w, &h);
          if (w <= 0 || h <= 0) {
            w = ev.window.data1;
            h = ev.window.data2;
          }
          if (w <= 0 || h <= 0) {
            SDL_GetWindowSize((SDL_Window*)_handle, &w, &h);
          }
          if (w > 0 && h > 0 && _listener) {
            _listener->on_fb_resize(w, h);
          }
        } else if (ev.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) {
          _active = true;
        } else if (ev.window.event == SDL_WINDOWEVENT_FOCUS_LOST) {
          _active = false;
        }
      } break;
      case SDL_MOUSEBUTTONDOWN:
        [[fallthrough]];
      case SDL_MOUSEBUTTONUP: {
        const auto butt = map_button(ev.button.button);
        if (butt && _listener) {
          _listener->on_mouse_button(*butt, ev.button.state == SDL_PRESSED);
        }
      } break;
      case SDL_MOUSEMOTION: {
        if (_listener) {
          if (_grabbed) {
            _cursor_x += (f64)ev.motion.xrel;
            _cursor_y += (f64)ev.motion.yrel;
          } else {
            _cursor_x = (f64)ev.motion.x;
            _cursor_y = (f64)ev.motion.y;
          }
          _listener->on_cursor_pos(_cursor_x, _cursor_y);
        }
      } break;
      case SDL_MOUSEWHEEL: {
        if (_listener) {
          _listener->on_scroll((f64)ev.wheel.y);
        }
      } break;
      case SDL_KEYDOWN:
        [[fallthrough]];
      case SDL_KEYUP: {
        const auto key = map_scancode(ev.key.keysym.scancode);
        if (key && _listener) {
          _listener->on_key(*key, ev.key.state == SDL_PRESSED, ev.key.repeat != 0);
        }
      } break;
      case SDL_TEXTINPUT: {
        if (_listener) {
          for (const char* p = ev.text.text; *p; ++p) {
            _listener->on_char((u32)(u8)*p);
          }
        }
      } break;
      case SDL_CONTROLLERDEVICEADDED: {
        if (!_controller && SDL_IsGameController(ev.cdevice.which)) {
          _controller = SDL_GameControllerOpen(ev.cdevice.which);
        }
      } break;
      case SDL_CONTROLLERDEVICEREMOVED: {
        if (_controller) {
          SDL_Joystick* joy = SDL_GameControllerGetJoystick((SDL_GameController*)_controller);
          if (joy && SDL_JoystickInstanceID(joy) == ev.cdevice.which) {
            SDL_GameControllerClose((SDL_GameController*)_controller);
            _controller = nullptr;
            for (int i = 0; i < SDL_NumJoysticks(); ++i) {
              if (SDL_IsGameController(i)) {
                _controller = SDL_GameControllerOpen(i);
                if (_controller) {
                  break;
                }
              }
            }
          }
        }
      } break;
      case SDL_CONTROLLERBUTTONDOWN:
        [[fallthrough]];
      case SDL_CONTROLLERBUTTONUP: {
        const auto butt =
          map_gamepad_button(static_cast<SDL_GameControllerButton>(ev.cbutton.button));
        if (butt && _listener) {
          _listener->on_gamepad_button(*butt, ev.cbutton.state == SDL_PRESSED);
        }
      } break;
      case SDL_CONTROLLERAXISMOTION: {
        const auto axis = map_gamepad_axis(static_cast<SDL_GameControllerAxis>(ev.caxis.axis));
        if (axis && _listener) {
          f32 value = static_cast<f32>(ev.caxis.value) / 32767.f;
          if (*axis == GamepadAxis::LeftTrigger || *axis == GamepadAxis::RightTrigger) {
            value = ran::clamp(value, 0.f, 1.f);
          }
          _listener->on_gamepad_axis(*axis, value);
        }
      } break;
      case SDL_FINGERDOWN: {
        if (!_touch_active) {
          _touch_active = true;
          _touch_finger = ev.tfinger.fingerId;
          if (_grabbed) {
            if (_listener) {
              _listener->on_cursor_pos(_cursor_x, _cursor_y);
            }
          } else {
            _cursor_x = (f64)ev.tfinger.x * (f64)fb_w;
            _cursor_y = (f64)ev.tfinger.y * (f64)fb_h;
            if (_listener) {
              _listener->on_cursor_pos(_cursor_x, _cursor_y);
              _touch_left_pressed = true;
              _listener->on_mouse_button(MouseButton::Left, true);
            }
          }
        }
      } break;
      case SDL_FINGERMOTION: {
        if (_touch_active && ev.tfinger.fingerId == _touch_finger && _listener) {
          if (_grabbed) {
            _cursor_x += (f64)ev.tfinger.dx * (f64)fb_w;
            _cursor_y += (f64)ev.tfinger.dy * (f64)fb_h;
          } else {
            _cursor_x = (f64)ev.tfinger.x * (f64)fb_w;
            _cursor_y = (f64)ev.tfinger.y * (f64)fb_h;
          }
          _listener->on_cursor_pos(_cursor_x, _cursor_y);
        }
      } break;
      case SDL_FINGERUP: {
        if (_touch_active && ev.tfinger.fingerId == _touch_finger) {
          _touch_active = false;
          if (!_grabbed && _listener) {
            _cursor_x = (f64)ev.tfinger.x * (f64)fb_w;
            _cursor_y = (f64)ev.tfinger.y * (f64)fb_h;
            _listener->on_cursor_pos(_cursor_x, _cursor_y);
          }
          if (_touch_left_pressed) {
            _touch_left_pressed = false;
            if (_listener) {
              _listener->on_mouse_button(MouseButton::Left, false);
            }
          }
        }
      } break;
    }
  }

  const u64 now = SDL_GetPerformanceCounter();
  const u64 freq = SDL_GetPerformanceFrequency();
  f64 dt = 1.0 / 60.0;
  if (_last_perf_counter != 0 && freq > 0) {
    dt = std::clamp((f64)(now - _last_perf_counter) / (f64)freq, 0.0, 0.1);
  }
  _last_perf_counter = now;

  static constexpr f64 STICK_DEADZONE = 0.15;
  static constexpr f64 STICK_CURSOR_SPEED = 750.0;
  if (_controller && _listener) {
    auto* gc = (SDL_GameController*)_controller;
    const f64 rx = (f64)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0;
    const f64 ry = (f64)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0;
    const f64 mag = std::hypot(rx, ry);
    if (mag > STICK_DEADZONE) {
      const f64 norm = std::min((mag - STICK_DEADZONE) / (1.0 - STICK_DEADZONE), 1.0);
      const f64 speed = norm * (0.35 + 0.65 * norm) * STICK_CURSOR_SPEED * dt;
      _cursor_x += (rx / mag) * speed;
      _cursor_y += (ry / mag) * speed;
      if (!_grabbed) {
        _cursor_x = std::clamp(_cursor_x, 0.0, (f64)(fb_w - 1));
        _cursor_y = std::clamp(_cursor_y, 0.0, (f64)(fb_h - 1));
      }
      _listener->on_cursor_pos(_cursor_x, _cursor_y);
    }
  }
}

void Display::swap_buffers() {
  if (_handle) {
    SDL_GL_SwapWindow((SDL_Window*)_handle);
  }
}

void Display::set_swap_interval(i32 interval) {
  SDL_GL_SetSwapInterval(interval);
}

bool Display::is_active() const {
  if (!_handle) {
    return false;
  }
  return (SDL_GetWindowFlags((SDL_Window*)_handle) & SDL_WINDOW_INPUT_FOCUS) != 0;
}

void Display::close() {
  _should_close = true;
}

bool Display::should_close() const {
  return _should_close;
}

std::pair<i32, i32> Display::fb_size() const {
  int w = 0, h = 0;
  if (_handle) {
    SDL_GL_GetDrawableSize((SDL_Window*)_handle, &w, &h);
    if (w <= 0 || h <= 0) {
      SDL_GetWindowSize((SDL_Window*)_handle, &w, &h);
    }
  }
  return {w, h};
}

void Display::set_grabbed(bool grabbed) {
  _grabbed = grabbed;
  SDL_SetRelativeMouseMode(grabbed ? SDL_TRUE : SDL_FALSE);
  if (grabbed) {
    _touch_active = false;
    if (_touch_left_pressed) {
      _touch_left_pressed = false;
      if (_listener) {
        _listener->on_mouse_button(MouseButton::Left, false);
      }
    }
  } else {
    auto [w, h] = fb_size();
    if (w > 0 && h > 0) {
      _cursor_x = (f64)w * 0.5;
      _cursor_y = (f64)h * 0.5;
      if (_listener) {
        _listener->on_cursor_pos(_cursor_x, _cursor_y);
      }
    }
  }
}

bool Display::is_grabbed() const {
  return _grabbed;
}

} // namespace kawa
