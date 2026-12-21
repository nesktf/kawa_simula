#include "script/draw_api.hpp"

#include "assets/asset_manager.hpp"
#include "assets/sprite.hpp"
#include "render/renderer2d.hpp"
#include "script/stage_api.hpp"
#include "script/task_api.hpp"
#include "util/logger.hpp"

namespace kawa {

namespace {

BlendMode parse_blend_mode(sol::optional<std::string_view> str) {
  if (!str) {
    return BlendMode::Alpha;
  }
  if (*str == "add") {
    return BlendMode::Add;
  }
  if (*str == "multiply") {
    return BlendMode::Multiply;
  }
  return BlendMode::Alpha;
}

TextAlign parse_text_align(sol::optional<std::string_view> str) {
  if (!str) {
    return TextAlign::Left;
  }
  if (*str == "center") {
    return TextAlign::Center;
  }
  if (*str == "right") {
    return TextAlign::Right;
  }
  return TextAlign::Left;
}

ran::Vec4f32 unpack_rgba(u32 rgba, f32 alpha_mult) {
  return {
    static_cast<f32>((rgba >> 24) & 0xFF) / 255.f,
    static_cast<f32>((rgba >> 16) & 0xFF) / 255.f,
    static_cast<f32>((rgba >> 8) & 0xFF) / 255.f,
    (static_cast<f32>(rgba & 0xFF) / 255.f) * ran::clamp(alpha_mult, 0.f, 1.f),
  };
}

SpriteId resolve_sprite_id(sol::object obj) {
  if (obj.is<LuaSpriteRef>()) {
    return obj.as<LuaSpriteRef>().id;
  }
  if (obj.is<LuaAnimRef>()) {
    const auto& anim = AssetManager::get_anim(obj.as<LuaAnimRef>().id);
    const auto frames = anim.frames();
    return frames.empty() ? AssetManager::DEFAULT_SPRITE : frames[0];
  }
  if (obj.is<SpriteId>()) {
    return obj.as<SpriteId>();
  }
  const auto first_anim = [&](AnimId id) {
    const auto& anim = AssetManager::get_anim(id);
    const auto frames = anim.frames();
    kawa_assert(!frames.empty()); // anims without sprites shouldn't exist
    return frames[0];
  };
  if (obj.is<SpriteOrAnim>()) {
    const auto sa = obj.as<SpriteOrAnim>();
    if (sa.is_anim()) {
      return first_anim(sa.as_anim());
    }
    return sa.as_sprite();
  }
  if (obj.is<AnimId>()) {
    return first_anim(obj.as<AnimId>());
  }
  if (obj.get_type() == sol::type::number) {
    return static_cast<SpriteId>(obj.as<u32>());
  }
  if (obj.get_type() == sol::type::string) {
    if (auto key = NamespacedKey::parse(obj.as<std::string_view>())) {
      return AssetManager::find_sprite(*key);
    }
  }
  return AssetManager::DEFAULT_SPRITE;
}

FontId resolve_font_id(sol::object obj) {
  if (obj.is<LuaFontRef>()) {
    return obj.as<LuaFontRef>().id;
  }
  if (obj.is<FontId>()) {
    return obj.as<FontId>();
  }
  if (obj.get_type() == sol::type::number) {
    return static_cast<FontId>(obj.as<u32>());
  }
  if (obj.get_type() == sol::type::string) {
    if (auto key = NamespacedKey::parse(obj.as<std::string_view>())) {
      return AssetManager::find_font(*key);
    }
  }
  return AssetManager::DEFAULT_FONT;
}

} // namespace

void LuaContext::register_draw_api(LuaContext& ctx) {
  sol::table api = ctx.lua()["kawa"];

  api.set_function("draw_sprite", [](sol::object sprite_obj, sol::table opts) {
    auto layer = Renderer2D::active_hook_layer();
    if (!layer) {
      kawa_warn("kawa.draw_sprite called outside of a render hook");
      return;
    }

    auto pos = LuaContext::parse_vec2(opts["pos"]);
    if (!pos) {
      kawa_warn("kawa.draw_sprite missing valid 'pos'");
      return;
    }

    const u32 color_rgba = opts.get_or("color", 0xFFFFFFFFu);
    const f32 alpha = opts.get_or("alpha", 1.f);

    const SpriteDrawOpts draw_opts{
      .pos = *pos,
      .scale = LuaContext::parse_scale(opts["scale"]),
      .rot = opts.get_or("rot", 0.f),
      .color = unpack_rgba(color_rgba, alpha),
      .blend = parse_blend_mode(opts.get<sol::optional<std::string_view>>("blend")),
      .flip_x = opts.get_or("flip_x", false),
      .flip_y = opts.get_or("flip_y", false),
    };
    Renderer2D::draw_sprite(*layer, resolve_sprite_id(sprite_obj), draw_opts);
  });

  api.set_function("draw_rect", [](sol::table opts) {
    auto layer = Renderer2D::active_hook_layer();
    if (!layer) {
      kawa_warn("kawa.draw_rect called outside of a render hook");
      return;
    }

    auto pos = LuaContext::parse_vec2(opts["pos"]);
    auto size = LuaContext::parse_vec2(opts["size"]);
    if (!pos || !size) {
      kawa_warn("kawa.draw_rect missing valid 'pos' or 'size'");
      return;
    }

    const u32 color_rgba = opts.get_or("color", 0xFFFFFFFFu);
    const f32 alpha = opts.get_or("alpha", 1.f);

    const RectDrawOpts draw_opts{
      .pos = *pos,
      .size = *size,
      .rot = opts.get_or("rot", 0.f),
      .color = unpack_rgba(color_rgba, alpha),
      .blend = parse_blend_mode(opts.get<sol::optional<std::string_view>>("blend")),
    };
    Renderer2D::draw_rect(*layer, draw_opts);
  });

  api.set_function("draw_text", [](sol::table opts) {
    auto layer = Renderer2D::active_hook_layer();
    if (!layer) {
      kawa_warn("kawa.draw_text called outside of a render hook");
      return;
    }

    auto text = opts.get<sol::optional<std::string_view>>("text");
    auto pos = LuaContext::parse_vec2(opts["pos"]);
    if (!text || !pos) {
      kawa_warn("kawa.draw_text missing valid 'text' or 'pos'");
      return;
    }

    const u32 color_rgba = opts.get_or("color", 0xFFFFFFFFu);
    const u32 outline_rgba = opts.get_or("outline_color", 0x000000FFu);
    const f32 alpha = opts.get_or("alpha", 1.f);

    const TextDrawOpts draw_opts{
      .pos = *pos,
      .size = static_cast<u16>(opts.get_or("size", 0u)),
      .align = parse_text_align(opts.get<sol::optional<std::string_view>>("align")),
      .color = unpack_rgba(color_rgba, alpha),
      .outline_color = unpack_rgba(outline_rgba, alpha),
      .outline_size = static_cast<u8>(opts.get_or("outline_size", 0u)),
      .scale = LuaContext::parse_scale(opts["scale"]),
      .blend = parse_blend_mode(opts.get<sol::optional<std::string_view>>("blend")),
    };
    Renderer2D::draw_text(*layer, resolve_font_id(opts["font"]), *text, draw_opts);
  });
}

LuaVisualSprite LuaStage::spawn_particle(sol::table args) const {
  auto* ctx = LuaContext::ref_from_lua(sol::state_view(args.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  const auto pos = LuaContext::parse_vec2(args["pos"]).value_or(Vec2f32{});
  const auto handle = _stage->spawn_visual_sprite(pos);
  auto* sprite = _stage->visual_sprite(handle);
  kawa_assert(sprite);
  if (auto s = LuaContext::parse_sprite_or_anim(args["sprite"])) {
    sprite->sprite = *s;
  }
  sprite->scale = LuaContext::parse_scale(args["scale"]);
  sprite->rot = args.get_or("rot", 0.f);
  sprite->ang_speed = args.get_or("ang_speed", 0.f);
  sprite->color = args.get_or("color", 0xFFFFFFFFu);
  sprite->color_end = args.get_or("color_end", 0x00FFFFFFu);
  sprite->alpha = args.get_or("alpha", 1.f);
  sprite->alpha_end = args.get_or("alpha_end", 0.f);
  sprite->timeout = args.get_or("timeout", 1u);
  sprite->layer = LuaContext::parse_layer(args.get<sol::optional<std::string_view>>("layer"));
  sprite->blend = LuaContext::parse_blend(args.get<sol::optional<std::string_view>>("blend"));
  sprite->required = args.get_or("required", false);
  if (args["movement"].valid() && args["movement"].is<MovementState>()) {
    sprite->movement = args["movement"].get<MovementState>();
  }
  if (auto task = args.get<sol::optional<sol::protected_function>>("task")) {
    sol::variadic_results task_args;
    task_args.push_back(sol::make_object(ctx->lua(), LuaVisualSprite{*_stage, handle}));
    auto task_handle = ctx->tasks().spawn_immediate(*task, task_args);
    ctx->tasks().bind_entity(task_handle, EntityHandle{handle});
  }
  return LuaVisualSprite{*_stage, handle};
}

sol::table LuaStage::spawn_particle_n(u32 n, sol::protected_function spawner) const {
  auto* ctx = LuaContext::ref_from_lua(sol::state_view(spawner.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  auto lua = ctx->lua();
  sol::table out = lua.create_table();
  for (u32 i = 1; i <= n; ++i) {
    auto result = spawner(i);
    if (!result.valid()) {
      sol::error err = result;
      kawa_error("spawn_particle_n callback failed: {}", err.what());
      break;
    }
    out[i] = spawn_particle(result.get<sol::table>());
  }
  return out;
}

LuaVisualSprite LuaStage::spawn_sprite(sol::table args) const {
  if (!args["timeout"].valid()) {
    args["timeout"] = 0;
  }
  return spawn_particle(args);
}

LuaVisualText LuaStage::spawn_text(sol::table args) const {
  auto* ctx = LuaContext::ref_from_lua(sol::state_view(args.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  const auto pos = LuaContext::parse_vec2(args["pos"]).value_or(Vec2f32{});
  const auto handle = _stage->spawn_visual_text(pos);
  auto* text = _stage->visual_text(handle);
  kawa_assert(text);
  text->text = args.get_or("text", std::string{});
  if (auto font = LuaContext::parse_font(args["font"])) {
    text->font = *font;
  }
  text->scale = LuaContext::parse_scale(args["scale"]);
  text->rot = args.get_or("rot", 0.f);
  text->size = static_cast<u16>(args.get_or("size", 0u));
  const auto align = args.get_or("align", std::string_view{"left"});
  text->align = align == "center" ? TextAlign::Center
              : align == "right"  ? TextAlign::Right
                                  : TextAlign::Left;
  text->color = args.get_or("color", 0xFFFFFFFFu);
  text->outline_color = args.get_or("outline_color", 0x000000FFu);
  text->outline_size = static_cast<u8>(args.get_or("outline_size", 0u));
  text->alpha = args.get_or("alpha", 1.f);
  text->layer = LuaContext::parse_layer(args.get<sol::optional<std::string_view>>("layer"));
  text->timeout = args.get_or("timeout", 0u);
  if (auto task = args.get<sol::optional<sol::protected_function>>("task")) {
    sol::variadic_results task_args;
    task_args.push_back(sol::make_object(ctx->lua(), LuaVisualText{*_stage, handle}));
    auto task_handle = ctx->tasks().spawn_immediate(*task, task_args);
    ctx->tasks().bind_entity(task_handle, EntityHandle{handle});
  }
  return LuaVisualText{*_stage, handle};
}

LuaVisualSprite::LuaVisualSprite(Stage& stage, const EntityHandle& handle) noexcept :
    LuaEntity(stage, handle) {}

VisualSprite& LuaVisualSprite::_get() const {
  const auto typed = _handle.to_typed<EntityKind::VisualSprite>();
  auto* sprite = _stage->visual_sprite(*typed);
  if (!sprite) {
    throw sol::error("VisualSprite is not alive");
  }
  return *sprite;
}

Vec2f32& LuaVisualSprite::pos() const {
  return _get().pos;
}

void LuaVisualSprite::set_pos(const Vec2f32& value) const {
  _get().pos = value;
}

Vec2f32& LuaVisualSprite::scale() const {
  return _get().scale;
}

void LuaVisualSprite::set_scale(const Vec2f32& value) const {
  _get().scale = value;
}

f32 LuaVisualSprite::rot() const {
  return _get().rot;
}

void LuaVisualSprite::set_rot(f32 value) const {
  _get().rot = value;
}

f32 LuaVisualSprite::ang_speed() const {
  return _get().ang_speed;
}

void LuaVisualSprite::set_ang_speed(f32 value) const {
  _get().ang_speed = value;
}

u32 LuaVisualSprite::color() const {
  return _get().color;
}

void LuaVisualSprite::set_color(u32 value) const {
  _get().color = value;
}

f32 LuaVisualSprite::alpha() const {
  return _get().alpha;
}

void LuaVisualSprite::set_alpha(f32 value) const {
  _get().alpha = value;
}

bool LuaVisualSprite::visible() const {
  return _get().visible;
}

void LuaVisualSprite::set_visible(bool value) const {
  _get().visible = value;
}

void LuaVisualSprite::set_sprite(SpriteOrAnim sprite) const {
  auto& value = _get();
  value.sprite = sprite;
  value.anim.reset();
}

void LuaVisualSprite::set_movement(const MovementState& movement) const {
  _get().movement = movement;
}

void LuaVisualSprite::show() const {
  _get().visible = true;
}

void LuaVisualSprite::hide() const {
  _get().visible = false;
}

void LuaVisualSprite::kill() const {
  _stage->kill_visual_sprite(*_handle.to_typed<EntityKind::VisualSprite>());
}

sol::table LuaVisualSprite::events() const {
  const auto& sprite = _get();
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  out["killed"] = LuaEvent{sprite.killed_event(), _stage->tasks()};
  return out;
}

LuaVisualText::LuaVisualText(Stage& stage, const EntityHandle& handle) noexcept :
    LuaEntity(stage, handle) {}

VisualText& LuaVisualText::_get() const {
  const auto typed = _handle.to_typed<EntityKind::VisualText>();
  auto* text = _stage->visual_text(*typed);
  if (!text) {
    throw sol::error("VisualText is not alive");
  }
  return *text;
}

Vec2f32& LuaVisualText::pos() const {
  return _get().pos;
}

void LuaVisualText::set_pos(const Vec2f32& value) const {
  _get().pos = value;
}

Vec2f32& LuaVisualText::scale() const {
  return _get().scale;
}

void LuaVisualText::set_scale(const Vec2f32& value) const {
  _get().scale = value;
}

f32 LuaVisualText::rot() const {
  return _get().rot;
}

void LuaVisualText::set_rot(f32 value) const {
  _get().rot = value;
}

u32 LuaVisualText::color() const {
  return _get().color;
}

void LuaVisualText::set_color(u32 value) const {
  _get().color = value;
}

f32 LuaVisualText::alpha() const {
  return _get().alpha;
}

void LuaVisualText::set_alpha(f32 value) const {
  _get().alpha = value;
}

bool LuaVisualText::visible() const {
  return _get().visible;
}

void LuaVisualText::set_visible(bool value) const {
  _get().visible = value;
}

std::string LuaVisualText::text() const {
  return _get().text;
}

void LuaVisualText::set_text(std::string_view text) const {
  _get().text = text;
}

void LuaVisualText::show() const {
  _get().visible = true;
}

void LuaVisualText::hide() const {
  _get().visible = false;
}

void LuaVisualText::kill() const {
  _stage->kill_visual_text(*_handle.to_typed<EntityKind::VisualText>());
}

sol::table LuaVisualText::events() const {
  const auto& text = _get();
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  out["killed"] = LuaEvent{text.killed_event(), _stage->tasks()};
  return out;
}

sol::table LuaStage::events() const {
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  auto& manager = _stage->tasks();
  const auto& events = _stage->events();
  out["input_confirm"] = LuaEvent{events.input_confirm, manager};
  out["player_death"] = LuaEvent{events.player_death, manager};
  out["player_bomb"] = LuaEvent{events.player_bomb, manager};
  out["pause"] = LuaEvent{events.pause, manager};
  out["resume"] = LuaEvent{events.resume, manager};
  return out;
}

} // namespace kawa
