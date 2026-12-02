#include "game.hpp"

#include "util/logger.hpp"

#include <glad/glad.h>

namespace kawa {

GameContext::GameContext() : _script(), _display(), _stage() {}

GameContext::~GameContext() {
  _stage.reset();
  _display.destroy();
  _script.reset();
  kawa_info("bye bye! (in mario voice)");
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
  kawa_assert(s_the_game, "Game uninitialized");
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

  _display.init("kawa", display_mode, s_start_fullscreen, this);
  kawa_info("Display initialized");

  if (!gladLoadGLLoader((GLADloadproc)Display::proc_address_func())) {
    kawa_panic("Failed to initialize GLAD");
  }

  _script = ScriptContext::create();
  kawa_info("Script context initialized");

  kawa_info("Ohayou1!1!!!");
}

void GameContext::run() {}

void GameContext::on_fb_resize(i32 width, i32 height) {
  KAWA_UNUSED(width);
  KAWA_UNUSED(height);
}

void GameContext::on_mouse_button(InputButton button, bool pressed) {
  KAWA_UNUSED(button);
  KAWA_UNUSED(pressed);
}

void GameContext::on_cursor_pos(f64 xpos, f64 ypos) {
  KAWA_UNUSED(xpos);
  KAWA_UNUSED(ypos);
}

void GameContext::on_scroll(f64 yoffset) {
  KAWA_UNUSED(yoffset);
}

void GameContext::on_key(InputKey key, bool pressed, bool repeat) {
  KAWA_UNUSED(key);
  KAWA_UNUSED(pressed);
  KAWA_UNUSED(repeat);
}

void GameContext::on_char(u32 codepoint) {
  KAWA_UNUSED(codepoint);
}

} // namespace kawa
