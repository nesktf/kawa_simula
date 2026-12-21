#pragma once

#include "script/context_impl.hpp"

namespace kawa {

class LuaProjectile : public LuaEntity {
public:
  LuaProjectile(Stage& stage, const EntityHandle& handle) noexcept;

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
  u64 age() const;

  void set_sprite(SpriteOrAnim sprite) const;
  void set_movement(const MovementState& movement) const;
  void clear(sol::optional<bool> to_items) const;
  void kill() const;

  sol::table events() const;

private:
  Projectile& _get() const;
};

} // namespace kawa
