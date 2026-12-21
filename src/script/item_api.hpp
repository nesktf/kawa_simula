#pragma once

#include "script/context_impl.hpp"

namespace kawa {

class LuaItem : public LuaEntity {
public:
  LuaItem(Stage& stage, ItemHandle handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  Vec2f32& scale() const;
  void set_scale(const Vec2f32& value) const;
  u32 color() const;
  void set_color(u32 value) const;
  bool auto_collect() const;
  void set_auto_collect(bool value) const;

  void set_sprite(SpriteOrAnim sprite) const;
  void set_movement(const MovementState& movement) const;
  void magnet_to_player(sol::optional<f64> speed) const;
  void kill() const;

  sol::table events() const;

private:
  Item& _get() const;
};

} // namespace kawa
