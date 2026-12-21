#include "game.hpp"

#include "assets/asset_manager.hpp"
#include "model/registry.hpp"
#include "model/stage_type.hpp"
#include "package/mod_loader.hpp"
#include "render/renderer2d.hpp"
#include "util/logger.hpp"

#include <glad/glad.h>

#include <algorithm>
#include <atomic>
#include <chrono>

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

template<f64 FIXED_STEP, u64 MAX_CATCHUP_STEPS>
auto make_fixed_stepper() {
  using Clock = std::chrono::steady_clock;
  auto previous = Clock::now();
  f64 accumulator = 0.;
  return [=](auto&& func) mutable {
    const auto now = Clock::now();
    accumulator += std::chrono::duration<f64>(now - previous).count();
    previous = now;
    accumulator = std::min(accumulator, FIXED_STEP * 250.0);

    u32 steps = 0;
    for (; accumulator >= FIXED_STEP && steps < MAX_CATCHUP_STEPS; ++steps) {
      std::forward<decltype(func)>(func)();
      accumulator -= FIXED_STEP;
    }
    if (steps == MAX_CATCHUP_STEPS) {
      accumulator = 0.0;
    }
  };
};

} // namespace

GameContext::GameContext(GamePaths&& paths) :
    _paths(std::move(paths)), _display(), _input(), _script(), _saves(), _stage() {}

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

  if (EntityRegistry::stage_count() > 0) {
    const auto& stage_type = EntityRegistry::get_stage(static_cast<StageId>(0));
    NullPlayerId player_id;
    if (EntityRegistry::player_count() > 0) {
      player_id = static_cast<PlayerId>(0);
    }
    const u64 seed = static_cast<u64>(std::chrono::steady_clock::now().time_since_epoch().count());
    if (player_id) {
      const auto& player = EntityRegistry::get_player(*player_id);
      _stage.emplace(_script, stage_type, player, static_cast<PlayerShotId>(0), Difficulty::Normal,
                     seed);
      kawa_info("Started stage '{}'", stage_type.key().as_view());
    } else {
      kawa_error("Failed to start stage");
      return;
    }
  } else {
    kawa_error("No stages registered!");
    return;
  }

  _display.set_swap_interval(1);
  Renderer2D::toggle_playfield(true);

  const auto render_funny = [&] {
    const auto sprite = AssetManager::find_sprite(NamespacedKey::of("kawa_testmod", "cirno_p"));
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
    return [sprite, kdos_text](u32 w, u32 h) {
      TextDrawOpts text_opts{};
      text_opts.size = 22;

      SpriteDrawOpts sprite_opts{};
      sprite_opts.pos.y = 492;
      sprite_opts.pos.x = w - 192;

      Renderer2D::draw_text(DrawLayer::UiBg, FONT_ID_DEFAULT, kdos_text, text_opts);
      Renderer2D::draw_sprite(DrawLayer::UiBg, sprite, sprite_opts);
      text_opts.pos.y = h - 24;
      Renderer2D::draw_text(DrawLayer::UiBg, FONT_ID_DEFAULT, "Press F4 To Enter Setup",
                            text_opts);
    };
  }();

  static constexpr f64 FIXED_STEP = 1.0 / static_cast<f64>(TICKRATE);
  static constexpr u32 MAX_CATCHUP_STEPS = 5;

  auto stepper = make_fixed_stepper<FIXED_STEP, MAX_CATCHUP_STEPS>();
  while (!_display.should_close()) {
    _display.poll_events();
    stepper([&]() {
      _input.process_input();
      const auto& input = _input.state();

      if (input.just_pressed(InputAction::Pause)) {
        _stage->toggle_pause();
      }

      if (!_stage->is_paused()) {
        _stage->update(input);
      }
    });

    const auto [w, h] = _display.fb_size();
    const auto viewport = [&]() {
      auto vp = _stage->viewport();
      if (_stage->type().viewport_pos) {
        vp.pos = *_stage->type().viewport_pos;
      }
      return vp;
    }();

    Renderer2D::begin_frame(w, h, viewport);
    render_funny(w, h);
    _stage->draw();
    Renderer2D::end_frame();

    _display.swap_buffers();
  }
}

void GameContext::on_fb_resize(i32 width, i32 height) {
  if (_render_device) {
    _render_device->set_viewport(0, 0, width, height);
  }
}

void GameContext::on_mouse_button(MouseButton button, bool pressed) {
  _input.on_mouse_button(button, pressed);
}

void GameContext::on_cursor_pos(f64 xpos, f64 ypos) {
  KAWA_UNUSED(xpos);
  KAWA_UNUSED(ypos);
}

void GameContext::on_scroll(f64 yoffset) {
  KAWA_UNUSED(yoffset);
}

void GameContext::on_key(InputKey key, bool pressed, bool repeat) {
  _input.on_key(key, pressed, repeat);
}

void GameContext::on_gamepad_button(GamepadButton button, bool pressed) {
  _input.on_gamepad_button(button, pressed);
}

void GameContext::on_gamepad_axis(GamepadAxis axis, f32 value) {
  _input.on_gamepad_axis(axis, value);
}

void GameContext::on_char(u32 codepoint) {
  KAWA_UNUSED(codepoint);
}

} // namespace kawa
