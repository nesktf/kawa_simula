#pragma once

#include "render/display.hpp"
#include "script/context.hpp"
#include "stage/stage.hpp"
#include "util/optional.hpp"

namespace kawa {

class GameContext final : public IDisplayListener {
public:
  static GameContext& instance();

public:
  GameContext();
  ~GameContext();
  NTF_NO_MOVE(GameContext);
  NTF_NO_COPY(GameContext);

public:
  void init();
  void run();

public:
  void on_fb_resize(i32 width, i32 height) override;
  void on_mouse_button(InputButton button, bool pressed) override;
  void on_cursor_pos(f64 xpos, f64 ypos) override;
  void on_scroll(f64 yoffset) override;
  void on_key(InputKey key, bool pressed, bool repeat) override;
  void on_char(u32 codepoint) override;

public:
  Optional<ScriptContext> _script;
  Display _display;
  Optional<Stage> _stage;
};

} // namespace kawa
