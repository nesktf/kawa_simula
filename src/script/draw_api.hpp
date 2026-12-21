#pragma once

#include "script/context_impl.hpp"

namespace kawa {

class LuaVisualSprite : public LuaEntity {
public:
  LuaVisualSprite(Stage& stage, const EntityHandle& handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  Vec2f32& scale() const;
  void set_scale(const Vec2f32& value) const;
  f32 rot() const;
  void set_rot(f32 value) const;
  f32 ang_speed() const;
  void set_ang_speed(f32 value) const;
  u32 color() const;
  void set_color(u32 value) const;
  f32 alpha() const;
  void set_alpha(f32 value) const;
  bool visible() const;
  void set_visible(bool value) const;

  void set_sprite(SpriteOrAnim sprite) const;
  void set_movement(const MovementState& movement) const;
  void show() const;
  void hide() const;
  void kill() const;

  sol::table events() const;

private:
  VisualSprite& _get() const;
};

class LuaVisualText : public LuaEntity {
public:
  LuaVisualText(Stage& stage, const EntityHandle& handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  Vec2f32& scale() const;
  void set_scale(const Vec2f32& value) const;
  f32 rot() const;
  void set_rot(f32 value) const;
  u32 color() const;
  void set_color(u32 value) const;
  f32 alpha() const;
  void set_alpha(f32 value) const;
  bool visible() const;
  void set_visible(bool value) const;
  std::string text() const;
  void set_text(std::string_view text) const;

  void show() const;
  void hide() const;
  void kill() const;

  sol::table events() const;

private:
  VisualText& _get() const;
};

} // namespace kawa
