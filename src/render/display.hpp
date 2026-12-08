#pragma once

#include "core.hpp"

#include <utility>

namespace kawa {

enum class InputKey {
  KEY_NONE = 0,
  KEY_ESCAPE = 1,
  KEY_1 = 2,
  KEY_2 = 3,
  KEY_3 = 4,
  KEY_4 = 5,
  KEY_5 = 6,
  KEY_6 = 7,
  KEY_7 = 8,
  KEY_8 = 9,
  KEY_9 = 10,
  KEY_0 = 11,
  KEY_MINUS = 12,
  KEY_EQUALS = 13,
  KEY_BACK = 14,
  KEY_TAB = 15,
  KEY_Q = 16,
  KEY_W = 17,
  KEY_E = 18,
  KEY_R = 19,
  KEY_T = 20,
  KEY_Y = 21,
  KEY_U = 22,
  KEY_I = 23,
  KEY_O = 24,
  KEY_P = 25,
  KEY_LBRACKET = 26,
  KEY_RBRACKET = 27,
  KEY_RETURN = 28,
  KEY_LCONTROL = 29,
  KEY_A = 30,
  KEY_S = 31,
  KEY_D = 32,
  KEY_F = 33,
  KEY_G = 34,
  KEY_H = 35,
  KEY_J = 36,
  KEY_K = 37,
  KEY_L = 38,
  KEY_SEMICOLON = 39,
  KEY_APOSTROPHE = 40,
  KEY_GRAVE = 41,
  KEY_LSHIFT = 42,
  KEY_BACKSLASH = 43,
  KEY_Z = 44,
  KEY_X = 45,
  KEY_C = 46,
  KEY_V = 47,
  KEY_B = 48,
  KEY_N = 49,
  KEY_M = 50,
  KEY_COMMA = 51,
  KEY_PERIOD = 52,
  KEY_SLASH = 53,
  KEY_RSHIFT = 54,
  KEY_MULTIPLY = 55,
  KEY_LMENU = 56,
  KEY_SPACE = 57,
  KEY_CAPITAL = 58,
  KEY_F1 = 59,
  KEY_F2 = 60,
  KEY_F3 = 61,
  KEY_F4 = 62,
  KEY_F5 = 63,
  KEY_F6 = 64,
  KEY_F7 = 65,
  KEY_F8 = 66,
  KEY_F9 = 67,
  KEY_F10 = 68,
  KEY_F11 = 87,
  KEY_F12 = 88,
  KEY_UP = 200,
  KEY_LEFT = 203,
  KEY_RIGHT = 205,
  KEY_DOWN = 208,
};

enum class InputButton {
  BUTTON_NONE = -1,
  BUTTON_LEFT = 0,
  BUTTON_RIGHT = 1,
  BUTTON_MIDDLE = 2,
};

struct DisplayMode {
  i32 width{1};
  i32 height{1};
  i32 freq{60};
  i32 bpp{32};
  bool can_fullscreen{true};
};

class IDisplayListener {
public:
  virtual ~IDisplayListener() = default;
  virtual void on_fb_resize(i32 width, i32 height) = 0;
  virtual void on_mouse_button(InputButton button, bool pressed) = 0;
  virtual void on_cursor_pos(f64 xpos, f64 ypos) = 0;
  virtual void on_scroll(f64 yoffset) = 0;
  virtual void on_key(InputKey key, bool pressed, bool repeat) = 0;
  virtual void on_char(u32 codepoint) = 0;
};

class Display final {
public:
  static void* proc_address_func();

public:
  Display();
  ~Display();
  NTF_NO_COPY(Display);
  NTF_NO_MOVE(Display);

public:
  void init(const char* title, const DisplayMode& mode, bool fullscreen,
            IDisplayListener* listener);
  void destroy();
  void poll_events();
  void swap_buffers();
  void set_swap_interval(i32 interval);
  bool is_active() const;
  bool should_close() const;
  void close();
  std::pair<i32, i32> fb_size() const;
  void set_grabbed(bool grabbed);
  bool is_grabbed() const;

public:
  const DisplayMode& desktop_mode() const { return _mode; }

private:
  void* _handle{nullptr};
  void* _gl_context{nullptr};
  void* _controller{nullptr};
  IDisplayListener* _listener{nullptr};
  DisplayMode _mode{};
  f64 _cursor_x{0.0};
  f64 _cursor_y{0.0};
  u64 _last_perf_counter{0};
  i64 _touch_finger{-1};
  bool _grabbed{false};
  bool _should_close{false};
  bool _active{true};
  bool _touch_active{false};
  bool _touch_left_pressed{false};
  bool _trig_left_pressed{false};
  bool _trig_right_pressed{false};
  Array<bool, 4> _dpad_dirs{};
  Array<bool, 4> _stick_dirs{};
};

} // namespace kawa
