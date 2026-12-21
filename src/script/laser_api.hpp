#pragma once

#include "script/context_impl.hpp"

namespace kawa {

class LuaLaserLine : public LuaEntity {
public:
  LuaLaserLine(Stage& stage, LaserLineHandle handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  f32 width() const;
  void set_width(f32 value) const;
  u32 color() const;
  void set_color(u32 value) const;
  bool collision_active() const;
  u64 age() const;

  void set_endpoints(const Vec2f32& a, const Vec2f32& b) const;
  void set_pos_angle(const Vec2f32& pos, f32 angle, sol::optional<f64> length) const;
  void clear(sol::optional<bool> to_items) const;
  void kill() const;

  sol::table events() const;

private:
  LaserLine& _get() const;
};

class LuaCurvyLaser : public LuaEntity {
public:
  LuaCurvyLaser(Stage& stage, CurvyLaserHandle handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  f32 width() const;
  void set_width(f32 value) const;
  u32 color() const;
  void set_color(u32 value) const;
  bool collision_active() const;
  u64 age() const;

  void set_movement(const MovementState& movement) const;
  void clear(sol::optional<bool> to_items) const;
  void kill() const;

  sol::table events() const;

private:
  CurvyLaser& _get() const;
};

class LuaParametricLaser : public LuaEntity {
public:
  LuaParametricLaser(Stage& stage, ParametricLaserHandle handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  f32 width() const;
  void set_width(f32 value) const;
  u32 color() const;
  void set_color(u32 value) const;
  bool collision_active() const;
  u64 age() const;

  Vec2f32 pos_at(f32 t) const;
  void clear(sol::optional<bool> to_items) const;
  void kill() const;

  sol::table events() const;

private:
  ParametricLaser& _get() const;
};

} // namespace kawa
