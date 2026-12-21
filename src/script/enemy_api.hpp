#pragma once

#include "script/context_impl.hpp"

namespace kawa {

class LuaEnemy : public LuaEntity {
public:
  LuaEnemy(Stage& stage, EnemyHandle handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;

  f32 hp() const;
  void set_hp(f32 value) const;
  f32 max_hp() const;

  void set_sprite(SpriteOrAnim sprite) const;
  void set_movement(const MovementState& movement) const;
  void kill() const;

  sol::table events() const;

private:
  Enemy& _get() const;
};

} // namespace kawa
