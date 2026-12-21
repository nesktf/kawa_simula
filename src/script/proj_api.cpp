#include "script/proj_api.hpp"

#include "script/stage_api.hpp"
#include "script/task_api.hpp"
#include "util/logger.hpp"

namespace kawa {

namespace {

Vec2f32 parse_hitbox(sol::object obj, Vec2f32 def) {
  if (!obj.valid() || obj.get_type() == sol::type::nil) {
    return def;
  }
  if (obj.get_type() == sol::type::number) {
    const f32 value = obj.as<f32>();
    return {value, value};
  }
  return LuaContext::parse_vec2(obj).value_or(def);
}

void apply_projectile_flags(Projectile& projectile, sol::optional<sol::table> flags) {
  if (!flags) {
    return;
  }
  const auto set = [&](std::string_view name, Projectile::ProjFlags flag) {
    projectile.set_flag(flag, flags->get_or(name, false));
  };
  set("manual_angle", Projectile::FLAG_MANUAL_ANGLE);
  set("no_clear", Projectile::FLAG_NO_CLEAR);
  set("no_graze", Projectile::FLAG_NO_GRAZE);
  set("no_collision", Projectile::FLAG_NO_COLLISION);
  set("no_auto_remove", Projectile::FLAG_NO_AUTO_REMOVE);
  set("indestructible", Projectile::FLAG_INDESTRUCTIBLE);
  set("no_spawn_effect", Projectile::FLAG_NO_SPAWN_EFFECT);
  set("no_clear_effect", Projectile::FLAG_NO_CLEAR_EFFECT);
  set("no_clear_bonus", Projectile::FLAG_NO_CLEAR_BONUS);
}

void apply_projectile(Projectile& projectile, sol::table args, bool player_shot) {
  if (auto sprite = LuaContext::parse_sprite_or_anim(args["sprite"])) {
    projectile.sprite = *sprite;
  }
  projectile.scale = LuaContext::parse_scale(args["scale"]);
  projectile.rot = args.get_or("rot", 0.f);
  projectile.ang_speed = args.get_or("ang_speed", 0.f);
  projectile.color = args.get_or("color", 0xFFFFFFFFu);
  projectile.spawn_delay = args.get_or("spawn_delay", 0u);
  projectile.timeout = args.get_or("timeout", 0u);
  projectile.offscreen_margin = args.get_or("offscreen_margin", 32.f);
  projectile.hitbox.radius = parse_hitbox(args["hitbox"], {8.f, 8.f});

  if (auto graze = LuaContext::parse_vec2(args["graze_size"])) {
    projectile.graze.radius = *graze;
  } else if (args["graze_size"].get_type() == sol::type::number) {
    const f32 value = args.get_or("graze_size", 0.f);
    projectile.graze.radius = {value, value};
  }

  if (args["movement"].valid() && args["movement"].is<MovementState>()) {
    projectile.movement = args["movement"].get<MovementState>();
  }
  projectile.damage = args.get_or("damage", 0.f);
  projectile.blend = LuaContext::parse_blend(args.get<sol::optional<std::string_view>>("blend"));
  if (!player_shot) {
    projectile.set_layer(
      LuaContext::parse_layer(args.get<sol::optional<std::string_view>>("layer")));
  }
  apply_projectile_flags(projectile, args.get<sol::optional<sol::table>>("flags"));
}

void spawn_projectile_task(LuaContext& ctx, Stage& stage, sol::table args,
                           const EntityHandle& handle) {
  auto task = args.get<sol::optional<sol::protected_function>>("task");
  if (!task) {
    return;
  }
  sol::variadic_results task_args;
  task_args.push_back(sol::make_object(ctx.lua(), LuaProjectile{stage, handle}));
  const auto task_handle = ctx.tasks().spawn_immediate(*task, task_args);
  ctx.tasks().bind_entity(task_handle, handle);
}

} // namespace

LuaProjectile::LuaProjectile(Stage& stage, const EntityHandle& handle) noexcept :
    LuaEntity(stage, handle) {}

Projectile& LuaProjectile::_get() const {
  if (handle().kind() == EntityKind::EnemyProjectile) {
    const auto typed = handle().to_typed<EntityKind::EnemyProjectile>();
    if (auto* projectile = _stage->enemy_projectile(*typed)) {
      return *projectile;
    }
  } else if (handle().kind() == EntityKind::PlayerShot) {
    const auto typed = handle().to_typed<EntityKind::PlayerShot>();
    if (auto* projectile = _stage->player_shot(*typed)) {
      return *projectile;
    }
  }
  throw sol::error("Projectile is not alive");
}

Vec2f32& LuaProjectile::pos() const {
  return _get().pos;
}

void LuaProjectile::set_pos(const Vec2f32& value) const {
  _get().pos = value;
}

Vec2f32& LuaProjectile::scale() const {
  return _get().scale;
}

void LuaProjectile::set_scale(const Vec2f32& value) const {
  _get().scale = value;
}

f32 LuaProjectile::rot() const {
  return _get().rot;
}

void LuaProjectile::set_rot(f32 value) const {
  _get().rot = value;
}

f32 LuaProjectile::ang_speed() const {
  return _get().ang_speed;
}

void LuaProjectile::set_ang_speed(f32 value) const {
  _get().ang_speed = value;
}

u32 LuaProjectile::color() const {
  return _get().color;
}

void LuaProjectile::set_color(u32 value) const {
  _get().color = value;
}

u64 LuaProjectile::age() const {
  return _get().age;
}

void LuaProjectile::set_sprite(SpriteOrAnim sprite) const {
  auto& projectile = _get();
  projectile.sprite = sprite;
  projectile.anim.reset();
}

void LuaProjectile::set_movement(const MovementState& movement) const {
  _get().movement = movement;
}

void LuaProjectile::clear(sol::optional<bool> to_items) const {
  if (handle().kind() != EntityKind::EnemyProjectile) {
    throw sol::error("only enemy projectiles can be cleared");
  }
  const auto typed = handle().to_typed<EntityKind::EnemyProjectile>();
  _stage->clear_enemy_projectile(*typed, to_items.value_or(true));
}

void LuaProjectile::kill() const {
  if (handle().kind() == EntityKind::EnemyProjectile) {
    const auto typed = handle().to_typed<EntityKind::EnemyProjectile>();
    _stage->kill_enemy_projectile(*typed);
  } else {
    const auto typed = handle().to_typed<EntityKind::PlayerShot>();
    _stage->kill_player_shot(*typed);
  }
}

sol::table LuaProjectile::events() const {
  const auto& projectile = _get();
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  out["killed"] = LuaEvent{projectile.killed_event(), _stage->tasks()};
  out["cleared"] = LuaEvent{projectile.cleared_event(), _stage->tasks()};
  return out;
}

LuaProjectile LuaStage::spawn_proj(sol::table args) const {
  auto* ctx = LuaContext::ref_from_lua(sol::state_view(args.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  const auto pos = LuaContext::parse_vec2(args["pos"]).value_or(Vec2f32{});
  const auto handle = _stage->spawn_enemy_projectile(pos);
  auto* projectile = _stage->enemy_projectile(handle);
  kawa_assert(projectile);
  apply_projectile(*projectile, args, false);
  spawn_projectile_task(*ctx, *_stage, args, EntityHandle{handle});
  return LuaProjectile{*_stage, EntityHandle{handle}};
}

sol::table LuaStage::spawn_proj_n(u32 n, sol::protected_function spawner) const {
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
      kawa_error("spawn_proj_n callback failed: {}", err.what());
      break;
    }
    out[i] = spawn_proj(result.get<sol::table>());
  }
  return out;
}

LuaProjectile LuaStage::spawn_shot(sol::table args) const {
  auto* ctx = LuaContext::ref_from_lua(sol::state_view(args.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  const auto pos = LuaContext::parse_vec2(args["pos"]).value_or(Vec2f32{});
  const auto handle = _stage->spawn_player_shot(pos);
  auto* projectile = _stage->player_shot(handle);
  kawa_assert(projectile);
  apply_projectile(*projectile, args, true);
  spawn_projectile_task(*ctx, *_stage, args, EntityHandle{handle});
  return LuaProjectile{*_stage, EntityHandle{handle}};
}

sol::table LuaStage::spawn_shot_n(u32 n, sol::protected_function spawner) const {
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
      kawa_error("spawn_shot_n callback failed: {}", err.what());
      break;
    }
    out[i] = spawn_shot(result.get<sol::table>());
  }
  return out;
}

} // namespace kawa
