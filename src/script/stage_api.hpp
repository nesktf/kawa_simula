#pragma once

#include "script/context_impl.hpp"

namespace kawa {

class LuaEnemy;
class LuaProjectile;
class LuaItem;
class LuaVisualSprite;
class LuaVisualText;
class LuaLaserLine;
class LuaCurvyLaser;
class LuaParametricLaser;

class LuaStage {
public:
  explicit LuaStage(Stage& stage) noexcept;

public:
  static LuaStage current_stage(sol::this_state s);

public:
  f32 width() const;
  f32 height() const;
  Vec2f32 center() const;
  u32 ticks() const;
  Difficulty difficulty() const;
  StageViewport viewport() const;
  sol::table events() const;

  Rect bounds(sol::optional<f64> margin) const;
  bool in_bounds(sol::object pos, sol::optional<f64> margin) const;
  void shake(f64 strength) const;
  void clear_hazards(sol::optional<sol::table> opts) const;
  void bookmark(std::string_view name) const;
  void show_title(sol::optional<std::string_view> title,
                  sol::optional<std::string_view> subtitle) const;
  void finish() const;

  void clear_lasers(sol::optional<sol::table> opts) const;
  void clear_projs(sol::optional<sol::table> opts) const;

  sol::object nearest_enemy(sol::object pos, sol::optional<f64> max_dist) const;
  sol::table enemies_in_radius(sol::object pos, f64 radius) const;
  sol::object get_boss() const;

  void collect_all_items() const;

public:
  LuaEnemy spawn_enemy(std::string_view id, sol::variadic_args vargs) const;
  LuaProjectile spawn_proj(sol::table args) const;
  sol::table spawn_proj_n(u32 n, sol::protected_function spawner) const;
  LuaProjectile spawn_shot(sol::table args) const;
  sol::table spawn_shot_n(u32 n, sol::protected_function spawner) const;
  LuaItem spawn_item(sol::string_view id, sol::object pos, sol::variadic_args vargs) const;
  sol::table spawn_items(sol::object pos, sol::table counts) const;
  LuaVisualSprite spawn_particle(sol::table args) const;
  sol::table spawn_particle_n(u32 n, sol::protected_function spawner) const;
  LuaVisualSprite spawn_sprite(sol::table args) const;
  LuaVisualText spawn_text(sol::table args) const;
  LuaLaserLine spawn_laser_line(sol::table args) const;
  LuaCurvyLaser spawn_laser_curvy(sol::table args) const;
  LuaParametricLaser spawn_laser_parametric(sol::table args) const;

private:
  Ref<Stage> _stage;
};

} // namespace kawa
