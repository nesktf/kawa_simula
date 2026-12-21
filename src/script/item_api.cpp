#include "script/item_api.hpp"

#include "model/entity_type.hpp"
#include "model/registry.hpp"
#include "script/stage_api.hpp"
#include "script/task_api.hpp"

#include "util/logger.hpp"

#include <fmt/format.h>

namespace kawa {

LuaItem::LuaItem(Stage& stage, ItemHandle handle) noexcept : LuaEntity(stage, handle) {}

Item& LuaItem::_get() const {
  auto* item = _stage->entity_at(*_handle.to_typed<EntityKind::Item>());
  if (!item) {
    throw sol::error("Item is not alive");
  }
  return *item;
}

Vec2f32& LuaItem::pos() const {
  return _get().pos;
}

void LuaItem::set_pos(const Vec2f32& value) const {
  _get().pos = value;
}

Vec2f32& LuaItem::scale() const {
  return _get().scale;
}

void LuaItem::set_scale(const Vec2f32& value) const {
  _get().scale = value;
}

u32 LuaItem::color() const {
  return _get().color;
}

void LuaItem::set_color(u32 value) const {
  _get().color = value;
}

bool LuaItem::auto_collect() const {
  return _get().auto_collect;
}

void LuaItem::set_auto_collect(bool value) const {
  _get().auto_collect = value;
}

void LuaItem::set_sprite(SpriteOrAnim sprite) const {
  auto& item = _get();
  item.sprite = sprite;
  item.anim.reset();
}

void LuaItem::set_movement(const MovementState& movement) const {
  _get().movement = movement;
}

void LuaItem::magnet_to_player(sol::optional<f64> speed) const {
  auto& item = _get();
  item.magnet = true;
  if (speed) {
    item.magnet_speed = static_cast<f32>(*speed);
  }
}

void LuaItem::kill() const {
  _stage->kill_entity(*_handle.to_typed<EntityKind::Item>());
}

LuaItem LuaStage::spawn_item(sol::string_view id, sol::object pos_obj,
                             sol::variadic_args vargs) const {
  const auto resolved = LuaContext::resolve_key(*_stage, id);
  if (!resolved) {
    throw sol::error("Invalid item id");
  }
  const auto item_id = EntityRegistry::find_item_id(*resolved);
  if (!item_id) {
    throw sol::error(fmt::format("Item '{}' not found", resolved->as_view()));
  }
  const auto pos = LuaContext::parse_vec2(pos_obj).value_or(Vec2f32{});
  auto handle = _stage->spawn_item(EntityRegistry::get_item(*item_id), pos);

  auto* ctx = LuaContext::ref_from_lua(sol::state_view(vargs.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  const auto& type = EntityRegistry::get_item(*item_id);
  if (type.task) {
    sol::variadic_results args;
    args.push_back(sol::make_object(ctx->lua(), LuaItem{*_stage, handle}));
    LuaContext::append_args(args, vargs);
    const auto task = ctx->tasks().spawn_immediate(type.task->func(), args);
    ctx->tasks().bind_entity(task, EntityHandle{handle});
  }
  return LuaItem{*_stage, handle};
}

sol::table LuaStage::spawn_items(sol::object pos_obj, sol::table counts) const {
  auto* ctx = LuaContext::ref_from_lua(sol::state_view(counts.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  auto lua = ctx->lua();
  sol::table out = lua.create_table();
  const auto center = LuaContext::parse_vec2(pos_obj).value_or(Vec2f32{});
  sol::variadic_args no_args(lua.lua_state(), 1, 0);
  u32 index = 1;
  for (const auto& [key, value] : counts) {
    if (key.get_type() != sol::type::string) {
      continue;
    }
    const auto id = key.as<std::string>();
    const u32 count = value.as<u32>();
    for (u32 i = 0; i < count; ++i) {
      const Vec2f32 offset{static_cast<f32>((i % 5) - 2) * 8.f,
                           static_cast<f32>((i / 5) % 5) * 8.f};
      out[index++] = spawn_item(id, sol::make_object(lua, center + offset), no_args);
    }
  }
  return out;
}

sol::table LuaItem::events() const {
  const auto& item = _get();
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  out["collected"] = LuaEvent{item.collected_event(), _stage->tasks()};
  out["killed"] = LuaEvent{item.killed_event(), _stage->tasks()};
  return out;
}

void LuaContext::register_item(const NamespacedKey& key, sol::table args) {
  const auto sprite = LuaContext::parse_sprite_or_anim(args["sprite"]);
  if (!sprite) {
    kawa_error("Item type '{}' has no sprite defined", key.as_view());
    return;
  }
  auto result = EntityRegistry::register_item(key, *sprite);
  if (!result) {
    kawa_error("Failed to register item type '{}'", key.as_view());
    return;
  }
  auto& item = **result;
  if (auto indicator = LuaContext::parse_sprite_or_anim(args["indicator"]);
      indicator && !indicator->is_anim()) {
    item.indicator = indicator->as_sprite();
  }
  if (args["hitbox"].valid()) {
    item.hitbox = args.get_or("hitbox", item.hitbox);
  }
  if (args["auto_collect"].valid()) {
    item.auto_collect = args.get_or("auto_collect", item.auto_collect);
  }
  if (args["on_collect"].valid() && args["on_collect"].is<sol::protected_function>()) {
    item.on_collect.emplace(args["on_collect"].get<sol::protected_function>());
  }
  if (args["task"].valid() && args["task"].is<sol::protected_function>()) {
    item.task.emplace(args["task"].get<sol::protected_function>());
  }
}

} // namespace kawa
