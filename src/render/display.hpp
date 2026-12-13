#pragma once

#include "core.hpp"

#include <utility>

namespace kawa {

enum class InputKey : u8 {
  N0 = 0,
  N1,
  N2,
  N3,
  N4,
  N5,
  N6,
  N7,
  N8,
  N9,
  Q,
  W,
  E,
  R,
  T,
  Y,
  U,
  I,
  O,
  P,
  A,
  S,
  D,
  F,
  G,
  H,
  J,
  K,
  L,
  Z,
  X,
  C,
  V,
  B,
  N,
  M,
  Escape,
  Minus,
  Equals,
  Back,
  Tab,
  LBracket,
  RBracket,
  Return,
  LCtrl,
  Semicolon,
  Apostrophe,
  Grave,
  LShift,
  Backslash,
  Comma,
  Period,
  Slash,
  RShift,
  Multiply,
  LMenu,
  Space,
  Capital,
  F1,
  F2,
  F3,
  F4,
  F5,
  F6,
  F7,
  F8,
  F9,
  F10,
  F11,
  F12,
  Up,
  Left,
  Right,
  Down,
};

constexpr inline size_t INPUT_KEY_COUNT = static_cast<size_t>(InputKey::Down) + 1;

enum class MouseButton : u8 {
  Left = 0,
  Right,
  Middle,
};

constexpr inline size_t MOUSE_BUTTON_COUNT = static_cast<size_t>(MouseButton::Middle) + 1;

enum class GamepadButton : u8 {
  A,
  B,
  X,
  Y,
  LB,
  RB,
  Back,
  Start,
  Guide,
  LStick,
  RStick,
  DPadUp,
  DPadRight,
  DPadDown,
  DPadLeft,
};

constexpr inline size_t GAMEPAD_BUTTON_COUNT = static_cast<size_t>(GamepadButton::DPadLeft) + 1;

enum class GamepadAxis : u8 {
  LeftX = 0,
  LeftY,
  RightX,
  RightY,
  LeftTrigger,
  RightTrigger,
};

constexpr inline size_t GAMEPAD_AXIS_COUNT = static_cast<size_t>(GamepadAxis::RightTrigger) + 1;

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
  virtual void on_mouse_button(MouseButton button, bool pressed) = 0;
  virtual void on_cursor_pos(f64 xpos, f64 ypos) = 0;
  virtual void on_scroll(f64 yoffset) = 0;
  virtual void on_key(InputKey key, bool pressed, bool repeat) = 0;
  virtual void on_gamepad_button(GamepadButton button, bool pressed) = 0;
  virtual void on_gamepad_axis(GamepadAxis axis, f32 value) = 0;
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
  Array<bool, GAMEPAD_BUTTON_COUNT> _gamepad_buttons{};
  Array<f32, GAMEPAD_AXIS_COUNT> _gamepad_axes{};
  f64 _cursor_x{0.0};
  f64 _cursor_y{0.0};
  u64 _last_perf_counter{0};
  i64 _touch_finger{-1};
  bool _grabbed{false};
  bool _should_close{false};
  bool _active{true};
  bool _touch_active{false};
  bool _touch_left_pressed{false};
  bool _gamepad_connected{false};
};

} // namespace kawa
