#pragma once

#include "input/input_manager.hpp"
#include "package/mod_loader.hpp"
#include "package/save_store.hpp"
#include "render/device.hpp"
#include "render/display.hpp"
#include "script/context.hpp"
#include "stage/stage.hpp"
#include "util/optional.hpp"

#include <filesystem>

namespace kawa {

struct GamePaths {
  stdfs::path mods_dir;
  stdfs::path saves_dir;
  stdfs::path asset_dir;
};

class GameContext final : public IDisplayListener {
public:
  static GameContext& instance();

public:
  GameContext(GamePaths&& paths);
  ~GameContext();
  KAWA_NO_MOVE(GameContext);
  KAWA_NO_COPY(GameContext);

public:
  void run();

public:
  void on_fb_resize(i32 width, i32 height) override;
  void on_mouse_button(MouseButton button, bool pressed) override;
  void on_cursor_pos(f64 xpos, f64 ypos) override;
  void on_scroll(f64 yoffset) override;
  void on_key(InputKey key, bool pressed, bool repeat) override;
  void on_gamepad_button(GamepadButton button, bool pressed) override;
  void on_gamepad_axis(GamepadAxis axis, f32 value) override;
  void on_char(u32 codepoint) override;

public:
  GamePaths _paths;
  Display _display;
  InputManager _input;
  Unq<rhi::IRenderDevice> _render_device;
  ScriptContext _script;
  ModPackageList _packages;
  SaveStore _saves;
  Optional<Stage> _stage;
};

} // namespace kawa
