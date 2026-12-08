#include "game.hpp"

#include "assets/asset_manager.hpp"
#include "model/registry.hpp"
#include "package/mod_loader.hpp"
#include "util/logger.hpp"

#include <glad/glad.h>

#include <atomic>

namespace kawa {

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

GameContext::GameContext(GamePaths&& paths) :
    _paths(std::move(paths)), _display(), _script(), _saves(), _stage() {}

GameContext::~GameContext() {
  _stage.reset();
  EntityRegistry::destroy();
  AssetManager::destroy();
  _render_device.reset();
  _display.destroy();
  _script.reset();
  kawa_info("bye bye! (in mario voice)");
}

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
  kawa_debug("Display initialized");

  EntityRegistry::initialize();
  kawa_debug("Entity registry initialized");

  _render_device = rhi::IRenderDevice::create_device(rhi::RenderBackend::CoreOpenGL);
  kawa_assert(_render_device);
  if (!_render_device->init((void*)Display::proc_address_func())) {
    kawa_panic("Failed to initialize render device");
  }
  kawa_debug("Render device initialized: {}", _render_device->name());

  AssetManager::initialize(*_render_device);
  kawa_debug("Asset manager initialized");

  enum LoadState {
    INITIAL_LOADING,
    LOADING_ASSETS,
    MOD_SETUP,
  } _state = INITIAL_LOADING;

  std::atomic<bool> list_ready{false};
  ModPackageList::scan_and_load(_paths.mods_dir, _packages, list_ready);

  while (!list_ready.load()) {
    // TODO: render keiki_cuisine here
  }
  ModPackageList::finalize_thread();

  kawa_info("Mod list:");
  for (const auto& package : _packages.mods) {
    kawa_info("- id: {}", package.id.as_view());
    kawa_info("- author: {}", package.author);
    kawa_info("- entrypoint: {}", package.entrypoint.c_str());
    kawa_info("- name: {}", _packages.lang_store.translate(package.name_key));
    if (package.desc_key) {
      kawa_info("- desc: {}", _packages.lang_store.translate(*package.desc_key));
    }
    kawa_info("");
  }

  kawa_info("assets:");
  for (const auto& [mod_id, asset] : _packages.assets) {
    kawa_info("- sprites:");
    for (const auto& sprite : asset.sprites) {
      kawa_info("  - id: {}", sprite.id.as_view());
      kawa_info("  - path: {}", sprite.path.c_str());
    }
    kawa_info("- atlases:");
    for (const auto& atlas : asset.atlases) {
      kawa_info("  - path: {}", atlas.path.c_str());
      kawa_info("  - count: {}", atlas.sprite.size());
    }
    kawa_info("- fonts:");
    for (const auto& font : asset.fonts) {
      kawa_info("  - id: {}", font.id.as_view());
      kawa_info("  - path: {}", font.path.c_str());
    }
  }

  _state = LOADING_ASSETS;
  // TODO: load assets here...

  _state = MOD_SETUP;
  Vec<ModId> errored;
  const u32 mod_count = _script.init(_packages.lang_store, _saves,
                                     {_packages.mods.data(), _packages.mods.size()}, errored);
  kawa_info("Loaded {} mods", mod_count);

  kawa_info("Ohayou1!1!!!");
}

void GameContext::run() {
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  while (!_display.should_close()) {
    _display.poll_events();

    _render_device->clear(rhi::CLEAR_COLOR, rhi::Vec4f32{.2f, .2f, .2f, 1.f});

    _display.swap_buffers();
  }
}

void GameContext::on_fb_resize(i32 width, i32 height) {
  if (_render_device) {
    _render_device->set_viewport(0, 0, width, height);
  }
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
  KAWA_UNUSED(repeat);
  if (key == InputKey::KEY_ESCAPE && pressed) {
    _display.close();
  }
}

void GameContext::on_char(u32 codepoint) {
  KAWA_UNUSED(codepoint);
}

} // namespace kawa
