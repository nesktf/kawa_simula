#include "script/context_impl.hpp"

#include "assets/asset_manager.hpp"
#include "assets/sprite.hpp"
#include "render/renderer2d.hpp"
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

Vec2f32 parse_scale(sol::object obj) {
  if (!obj.valid() || obj.is<sol::nil_t>()) {
    return {1.f, 1.f};
  }
  if (obj.get_type() == sol::type::number) {
    const f32 s = obj.as<f32>();
    return {s, s};
  }
  if (auto v = LuaContext::parse_vec2(obj)) {
    return *v;
  }
  return {1.f, 1.f};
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
      .scale = parse_scale(opts["scale"]),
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
      .scale = parse_scale(opts["scale"]),
      .blend = parse_blend_mode(opts.get<sol::optional<std::string_view>>("blend")),
    };
    Renderer2D::draw_text(*layer, resolve_font_id(opts["font"]), *text, draw_opts);
  });
}

} // namespace kawa
