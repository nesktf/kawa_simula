#include "game.hpp"

#include "assets/asset_manager.hpp"
#include "core.hpp"
#include "model/registry.hpp"
#include "package/mod_loader.hpp"
#include "render/renderer2d.hpp"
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
  Renderer2D::destroy();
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

void GameContext::run() {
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

  AssetManager::initialize(_paths.asset_dir, *_render_device);
  kawa_debug("Asset manager initialized");

  Renderer2D::initialize(*_render_device);
  kawa_debug("Renderer2D initialized");

  std::atomic<bool> list_ready{false};
  ModPackageList::scan_and_load(_paths.mods_dir, _packages, list_ready);
  // TODO: render something while loading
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

  AssetManager::load_from_packages(_packages);

  Vec<ModId> errored;
  const u32 mod_count = _script.init(_packages.lang_store, _saves,
                                     {_packages.mods.data(), _packages.mods.size()}, errored);
  kawa_info("Loaded {} mods", mod_count);
  // TODO: clean up assets from errored mods

  kawa_info("Ohayou1!1!!!");

  SpriteId sprite = AssetManager::find_sprite(NamespacedKey::of("kawa_testmod", "cirno_p"));
#if 0
  chima::Spritesheet sheet("temp/ui.chima");
  AssetManager::load_sprites_from_sheet(sheet);
  sprite = AssetManager::find_sprite(NamespacedKey::of("kawa", "nitorin"));
#endif

  StageViewport vp{};
  Renderer2D::toggle_playfield(false);
  const auto kdos_text =
    fmt::format(R"(
  Kappa BIOS v1.0B, A Starry Hakkero Ally
  Copyright (C) XXXX, Kawashiro Inc.

KMD486 SX-40 at 40MHz
Memory Test: 32768K OK

Yamawaro Plug and Play BIOS Extension v0.1A
Copyright (C) XXXX, Yamashiro Inc.
  Detecting Master ROM          ... KDOS 1.0
  Detecting System Mount Point  ... {}
  Detecting Storage Mount Point ... {}
  Detecting Module Mount Point  ... {}
)",
                _paths.asset_dir.c_str(), _paths.saves_dir.c_str(), _paths.mods_dir.c_str());

  while (!_display.should_close()) {
    _display.poll_events();

    const auto [w, h] = _display.fb_size();
    TextDrawOpts text_opts{};
    text_opts.size = 22;

    SpriteDrawOpts sprite_opts{};
    sprite_opts.pos.y = 492;
    sprite_opts.pos.x = w - 192;
    Renderer2D::begin_frame(w, h, vp);
    Renderer2D::draw_text(DrawLayer::Ui, FONT_ID_DEFAULT, kdos_text, text_opts);
    Renderer2D::draw_sprite(DrawLayer::Ui, sprite, sprite_opts);
    text_opts.pos.y = h - 24;
    Renderer2D::draw_text(DrawLayer::Ui, FONT_ID_DEFAULT, "Press F4 To Enter Setup", text_opts);
    Renderer2D::end_frame();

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
