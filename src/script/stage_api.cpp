#include "script/context_impl.hpp"

namespace kawa {

#if 0
void LuaStage::register_story(std::string_view id, sol::table args) {
  KAWA_UNUSED(id);
  KAWA_UNUSED(args);
}

void LuaStage::register_stage(std::string_view id, sol::table args) {
  KAWA_UNUSED(id);
  KAWA_UNUSED(args);
}

LuaStage LuaStage::current_stage(sol::this_state s) {
  KAWA_UNUSED(s);
  return LuaStage{};
}

Rect LuaStage::bounds(sol::optional<f64> margin) const {
  KAWA_UNUSED(margin);
  return Rect{};
}

bool LuaStage::in_bounds(sol::object pos, sol::optional<f64> margin) const {
  KAWA_UNUSED(pos);
  KAWA_UNUSED(margin);
  return false;
}

void LuaStage::shake(f64 strength) const {
  KAWA_UNUSED(strength);
}

void LuaStage::clear_hazars(sol::table opts) const {
  KAWA_UNUSED(opts);
}

void LuaStage::bookmark(std::string_view name) const {
  KAWA_UNUSED(name);
}

void LuaStage::show_title(sol::optional<std::string_view> title,
                          sol::optional<std::string_view> subtitle) const {
  KAWA_UNUSED(title);
  KAWA_UNUSED(subtitle);
}

void LuaStage::finish() const {}

void LuaStage::clear_lasers(sol::optional<sol::table> opts) const {
  KAWA_UNUSED(opts);
}

void LuaStage::clear_projs(sol::optional<sol::table> opts) const {
  KAWA_UNUSED(opts);
}

sol::object LuaStage::nearest_enemy(sol::object pos, sol::optional<f64> max_dist) const {
  KAWA_UNUSED(pos);
  KAWA_UNUSED(max_dist);
  return sol::nil;
}

sol::table LuaStage::enemies_in_radius(sol::object pos, f64 radius) const {
  KAWA_UNUSED(pos);
  KAWA_UNUSED(radius);
  return sol::table{};
}

sol::object LuaStage::get_boss() const {
  return sol::nil;
}

void LuaStage::collect_all_items() const {}

LuaLaserLine LuaStage::spawn_laser_line(sol::table args) const {
  KAWA_UNUSED(args);
  return LuaLaserLine{EntityHandle{}};
}

LuaCurvyLaser LuaStage::spawn_laser_curvy(sol::table args) const {
  KAWA_UNUSED(args);
  return LuaCurvyLaser{EntityHandle{}};
}

LuaParametricLaser LuaStage::spawn_laser_parametric(sol::table args) const {
  KAWA_UNUSED(args);
  return LuaParametricLaser{EntityHandle{}};
}

LuaProjectile LuaStage::spawn_proj(sol::table args) const {
  KAWA_UNUSED(args);
  return LuaProjectile{};
}

sol::table LuaStage::spawn_proj_n(u32 n, sol::protected_function spawner) const {
  KAWA_UNUSED(n);
  KAWA_UNUSED(spawner);
  return sol::table{};
}

LuaEnemy LuaStage::spawn_enemy(std::string_view id, sol::variadic_args vargs) const {
  KAWA_UNUSED(id);
  KAWA_UNUSED(vargs);
  return LuaEnemy{EntityHandle{}};
}

LuaBoss LuaStage::spawn_boss(std::string id, sol::variadic_args vargs) const {
  KAWA_UNUSED(id);
  KAWA_UNUSED(vargs);
  return LuaBoss{};
}

LuaProjectile LuaStage::spawn_shot(sol::table args) const {
  KAWA_UNUSED(args);
  return LuaProjectile{};
}

LuaProjectile LuaStage::spawn_shot_n(u32 n, sol::protected_function spawner) const {
  KAWA_UNUSED(n);
  KAWA_UNUSED(spawner);
  return LuaProjectile{};
}

LuaItem LuaStage::spawn_item(sol::string_view id, sol::object pos,
                             sol::variadic_args vargs) const {
  KAWA_UNUSED(id);
  KAWA_UNUSED(pos);
  KAWA_UNUSED(vargs);
  return LuaItem{EntityHandle{}};
}

sol::table LuaStage::spawn_items(sol::object pos, sol::table counts) const {
  KAWA_UNUSED(pos);
  KAWA_UNUSED(counts);
  return sol::table{};
}

LuaVisualSprite LuaStage::spawn_particle(sol::table args) const {
  KAWA_UNUSED(args);
  return LuaVisualSprite{};
}

sol::table LuaStage::spawn_particle_n(u32 n, sol::protected_function spawner) const {
  KAWA_UNUSED(n);
  KAWA_UNUSED(spawner);
  return sol::table{};
}

LuaVisualSprite LuaStage::spawn_sprite(sol::table args) const {
  KAWA_UNUSED(args);
  return LuaVisualSprite{};
}

LuaVisualText LuaStage::spawn_text(sol::table args) const {
  KAWA_UNUSED(args);
  return LuaVisualText{};
}
#endif

void LuaContext::register_stage_api(LuaContext& ctx) {
  KAWA_UNUSED(ctx);
#if 0
  sol::table api = ctx.lua()["kawa"];

  api.set_function("register_story", [&ctx](std::string id, sol::table args) -> sol::object {
    KAWA_UNUSED(ctx);
    KAWA_UNUSED(id);
    KAWA_UNUSED(args);
    return sol::nil;
  });

  api.set_function("register_stage", [&ctx](std::string id, sol::table args) -> sol::object {
    KAWA_UNUSED(ctx);
    KAWA_UNUSED(id);
    KAWA_UNUSED(args);
    return sol::nil;
  });

  api.set_function("current_stage", &LuaStage::current_stage);

  // clang-format off
  api.new_usertype<LuaStage>("Stage",
    "bounds",                 &LuaStage::bounds,
    "in_bounds",              &LuaStage::in_bounds,
    "shake",                  &LuaStage::shake,
    "clear_hazars",           &LuaStage::clear_hazars,
    "bookmark",               &LuaStage::bookmark,
    "show_title",             &LuaStage::show_title,
    "finish",                 &LuaStage::finish,
    "clear_lasers",           &LuaStage::clear_lasers,
    "clear_projs",            &LuaStage::clear_projs,
    "nearest_enemy",          &LuaStage::nearest_enemy,
    "enemies_in_radius",      &LuaStage::enemies_in_radius,
    "get_boss",               &LuaStage::get_boss,
    "collect_all_items",      &LuaStage::collect_all_items,
    "spawn_laser_line",       &LuaStage::spawn_laser_line,
    "spawn_laser_curvy",      &LuaStage::spawn_laser_curvy,
    "spawn_laser_parametric", &LuaStage::spawn_laser_parametric,
    "spawn_proj",             &LuaStage::spawn_proj,
    "spawn_proj_n",           &LuaStage::spawn_proj_n,
    "spawn_enemy",            &LuaStage::spawn_enemy,
    "spawn_boss",             &LuaStage::spawn_boss,
    "spawn_shot",             &LuaStage::spawn_shot,
    "spawn_shot_n",           &LuaStage::spawn_shot_n,
    "spawn_item",             &LuaStage::spawn_item,
    "spawn_items",            &LuaStage::spawn_items,
    "spawn_particle",         &LuaStage::spawn_particle,
    "spawn_particle_n",       &LuaStage::spawn_particle_n,
    "spawn_sprite",           &LuaStage::spawn_sprite,
    "spawn_text",             &LuaStage::spawn_text
  );
  // clang-format on
#endif
}

} // namespace kawa
