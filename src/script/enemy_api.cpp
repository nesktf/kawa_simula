#include "script/enemy_api.hpp"

#include "model/entity_type.hpp"
#include "model/registry.hpp"
#include "script/stage_api.hpp"
#include "script/task_api.hpp"
#include "util/logger.hpp"

namespace kawa {

bool LuaEntity::is_alive() const {
  return _stage->entity_alive(*_handle.to_typed<EntityKind::Enemy>());
}

LuaEnemy::LuaEnemy(Stage& stage, EnemyHandle handle) noexcept :
    LuaEntity(stage, EntityHandle{handle}) {}

Enemy& LuaEnemy::_get() const {
  auto* enemy = _stage->entity_at(*_handle.to_typed<EntityKind::Enemy>());
  if (!enemy) {
    throw sol::error("Enemy is not alive");
  }
  return *enemy;
}

Vec2f32& LuaEnemy::pos() const {
  return _get().pos;
}

void LuaEnemy::set_pos(const Vec2f32& value) const {
  _get().pos = value;
}

f32 LuaEnemy::hp() const {
  return _get().hp;
}

void LuaEnemy::set_hp(f32 value) const {
  _get().hp = value;
}

f32 LuaEnemy::max_hp() const {
  return _get().max_hp;
}

void LuaEnemy::set_sprite(SpriteOrAnim sprite) const {
  auto& enemy = _get();
  enemy.sprite = sprite;
  enemy.anim.reset();
}

void LuaEnemy::set_movement(const MovementState& movement) const {
  _get().movement = movement;
}

void LuaEnemy::kill() const {
  _stage->kill_entity(*_handle.to_typed<EntityKind::Enemy>());
}

sol::table LuaEnemy::events() const {
  const auto& enemy = _get();
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  out["killed"] = LuaEvent{enemy.killed_event(), _stage->tasks()};
  return out;
}

LuaEnemy LuaStage::spawn_enemy(std::string_view id, sol::variadic_args vargs) const {
  const auto resolved = LuaContext::resolve_key(*_stage, id);
  if (!resolved) {
    throw sol::error(fmt::format("Invalid enemy id '{}'", id));
  }
  const auto enemy_id = EntityRegistry::find_enemy_id(*resolved);
  if (!enemy_id) {
    throw sol::error(fmt::format("Enemy '{}' not found", resolved->as_view()));
  }
  const auto& type = EntityRegistry::get_enemy(*enemy_id);
  const auto handle = _stage->spawn_enemy(type, {});

  auto* ctx = LuaContext::ref_from_lua(sol::state_view(vargs.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  sol::variadic_results args;
  args.push_back(sol::make_object(ctx->lua(), LuaEnemy{*_stage, handle}));
  LuaContext::append_args(args, vargs);
  const auto task = ctx->tasks().spawn_immediate(type.task().func(), args);
  ctx->tasks().bind_entity(task, EntityHandle{handle});
  return LuaEnemy{*_stage, handle};
}

void LuaContext::register_enemy(const NamespacedKey& key, sol::table args) {
  const auto sprite = LuaContext::parse_sprite_or_anim(args["sprite"]);
  if (!sprite) {
    kawa_error("Enemy type '{}' has no sprite defined", key.as_view());
    return;
  }
  if (!args["task"].valid() || !args["task"].is<sol::protected_function>()) {
    kawa_error("Enemy type '{}' has no task defined", key.as_view());
    return;
  }
  auto task = args["task"].get<sol::protected_function>();
  auto result = EntityRegistry::register_enemy(key, *sprite, LuaFuncRef{task});
  if (!result) {
    kawa_error("Failed to register enemy type '{}'", key.as_view());
  }
}

} // namespace kawa
