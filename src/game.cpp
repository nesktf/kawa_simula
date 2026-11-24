#include "game.hpp"

#include <glad/glad.h>

namespace okuu {

GameContext::GameContext() : _script(), _display() {}

GameContext::~GameContext() {
  _display.destroy();
  _script.reset();
  okuu_info("bye bye! (in mario voice)");
}

namespace {

GameContext* s_the_game = nullptr;

constexpr u32 s_default_win_width = 1280;
constexpr u32 s_default_win_height = 720;
#ifdef __SWITCH__
constexpr bool s_start_fullscreen = true;
#else
constexpr bool s_start_fullscreen = false;
#endif

} // namespace

GameContext& GameContext::instance() {
  okuu_assert(s_the_game, "Game uninitialized");
  return *s_the_game;
}

void GameContext::init() {
  static constexpr DisplayMode display_mode{
    .width = s_default_win_width,
    .height = s_default_win_height,
    .freq = 60,
    .bpp = 32,
    .can_fullscreen = true,
  };

  _display.init("okuu", display_mode, s_start_fullscreen, this);
  okuu_info("Display initialized");

  if (!gladLoadGLLoader((GLADloadproc)Display::proc_address_func())) {
    okuu_panic("Failed to initialize GLAD");
  }

  _script = ScriptContext::create();
  okuu_info("Script context initialized");

  okuu_info("Ohayou1!1!!!");
}

void GameContext::run() {}

void GameContext::on_fb_resize(i32 width, i32 height) {
  OKUU_UNUSED(width);
  OKUU_UNUSED(height);
}

void GameContext::on_mouse_button(InputButton button, bool pressed) {
  OKUU_UNUSED(button);
  OKUU_UNUSED(pressed);
}

void GameContext::on_cursor_pos(f64 xpos, f64 ypos) {
  OKUU_UNUSED(xpos);
  OKUU_UNUSED(ypos);
}

void GameContext::on_scroll(f64 yoffset) {
  OKUU_UNUSED(yoffset);
}

void GameContext::on_key(InputKey key, bool pressed, bool repeat) {
  OKUU_UNUSED(key);
  OKUU_UNUSED(pressed);
  OKUU_UNUSED(repeat);
}

void GameContext::on_char(u32 codepoint) {
  OKUU_UNUSED(codepoint);
}

} // namespace okuu
