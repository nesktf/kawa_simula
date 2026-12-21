#include "script/player_api.hpp"

#include "model/player_type.hpp"
#include "model/registry.hpp"
#include "script/task_api.hpp"
#include "util/logger.hpp"

namespace kawa {

LuaPlayer::LuaPlayer(Stage& stage) noexcept : _stage(stage) {}

LuaPlayer LuaPlayer::current_player(sol::this_state s) {
  sol::state_view lua(s);
  auto* ctx = LuaContext::ref_from_lua(lua);
  if (!ctx || !ctx->stage()) {
    throw sol::error("no active stage");
  }
  return LuaPlayer{*ctx->stage()};
}

PlayerState& LuaPlayer::_get() const {
  return _stage->player();
}

Vec2f32& LuaPlayer::pos() const {
  return _get().pos;
}

void LuaPlayer::set_pos(const Vec2f32& value) const {
  _get().pos = value;
}

Vec2f32 LuaPlayer::vel() const {
  return _get().vel;
}

f32 LuaPlayer::focus_delta() const {
  return _get().focus_delta;
}

bool LuaPlayer::is_focused() const {
  return _get().is_focused;
}

bool LuaPlayer::is_shooting() const {
  return _get().is_shooting;
}

bool LuaPlayer::is_bombing() const {
  return _get().is_bombing;
}

int LuaPlayer::lives() const {
  return static_cast<int>(_get().lives);
}

int LuaPlayer::bombs() const {
  return static_cast<int>(_get().bombs);
}

f32 LuaPlayer::power() const {
  return _get().power;
}

u64 LuaPlayer::score() const {
  return _get().score;
}

u64 LuaPlayer::graze() const {
  return _get().graze;
}

u32 LuaPlayer::invuln_ticks() const {
  return _get().invuln_ticks;
}

void LuaPlayer::set_invuln(u64 ticks) const {
  _get().invuln_ticks = static_cast<u32>(ticks);
}

void LuaPlayer::add_score(u64 amount) const {
  _get().score += amount;
}

void LuaPlayer::add_power(u64 amount) const {
  _get().power = ran::clamp(_get().power + static_cast<f32>(amount), 0.f, 4.f);
}

bool LuaPlayer::is_alive() const {
  return _get().alive;
}

sol::table LuaPlayer::events() const {
  const auto& player = _get();
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  auto& manager = _stage->tasks();
  out["shoot"] = LuaEvent{player.events().shoot, manager};
  out["bomb_used"] = LuaEvent{player.events().bomb_used, manager};
  out["hit"] = LuaEvent{player.events().hit, manager};
  out["death"] = LuaEvent{player.events().death, manager};
  out["respawn"] = LuaEvent{player.events().respawn, manager};
  out["focus_changed"] = LuaEvent{player.events().focus_changed, manager};
  out["power_changed"] = LuaEvent{player.events().power_changed, manager};
  out["graze"] = LuaEvent{player.events().graze, manager};
  out["item_collected"] = LuaEvent{player.events().item_collected, manager};
  return out;
}

void LuaContext::register_player(const NamespacedKey& key, sol::table args) {
  const auto name_key = LuaContext::lang_key_or(key, args["name"]);
  const auto idle = LuaContext::parse_sprite_or_anim(args["anims"]["idle"]);
  const auto portrait = LuaContext::parse_sprite_or_anim(args["portrait"]);
  if (!idle || !portrait) {
    kawa_error("Player type '{}' requires anims.idle and portrait", key.as_view());
    return;
  }

  auto result = EntityRegistry::register_player(key, name_key, *idle, *portrait);
  if (!result) {
    kawa_error("Failed to register player type '{}'", key.as_view());
    return;
  }
  auto& player = **result;

  if (const auto desc = LuaContext::parse_lang_key(key, args["desc"])) {
    player.desc_key = *desc;
  }

  if (args["anims"].get_type() == sol::type::table) {
    sol::table anims = args["anims"];
    if (auto left = LuaContext::parse_sprite_or_anim(anims["left"])) {
      player.anims.left = *left;
    }
    if (auto right = LuaContext::parse_sprite_or_anim(anims["right"])) {
      player.anims.right = *right;
    }
    if (auto left = LuaContext::parse_sprite_or_anim(anims["idle_to_left"]);
        left && left->is_anim()) {
      player.anims.idle_to_left = left->as_anim();
    }
    if (auto right = LuaContext::parse_sprite_or_anim(anims["idle_to_right"]);
        right && right->is_anim()) {
      player.anims.idle_to_right = right->as_anim();
    }
  }

  if (args["stats"].get_type() == sol::type::table) {
    sol::table stats = args["stats"];
    player.stats.speed = stats.get_or("speed", player.stats.speed);
    player.stats.focus_speed = stats.get_or("focus_speed", player.stats.focus_speed);
    player.stats.hitbox = stats.get_or("hitbox", player.stats.hitbox);
    player.stats.graze_radius = stats.get_or("graze_radius", player.stats.graze_radius);
    player.stats.pickup_radius = stats.get_or("pickup_radius", player.stats.pickup_radius);
    player.stats.poc_line = stats.get_or("poc_line", player.stats.poc_line);
    player.stats.max_power = stats.get_or("max_power", player.stats.max_power);
    player.stats.deathbomb_ticks = stats.get_or("deathbomb_ticks", player.stats.deathbomb_ticks);
  }

  if (args["shots"].get_type() != sol::type::table) {
    kawa_error("Player type '{}' has no shots table", key.as_view());
    return;
  }
  sol::table shots = args["shots"];
  for (const auto& [_, value] : shots) {
    if (value.get_type() != sol::type::table) {
      continue;
    }
    sol::table shot = value.as<sol::table>();
    const auto shot_id = shot.get_or("id", std::string{});
    if (shot_id.empty()) {
      kawa_error("Player type '{}' has a shot without an id", key.as_view());
      continue;
    }
    if (shot["shot"].get_type() != sol::type::function ||
        shot["bomb"].get_type() != sol::type::function) {
      kawa_error("Player type '{}' shot '{}' is missing shot/bomb tasks", key.as_view(), shot_id);
      continue;
    }

    auto shot_func = LuaFuncRef::from_object(shot["shot"]);
    auto bomb_func = LuaFuncRef::from_object(shot["bomb"]);
    if (!shot_func || !bomb_func) {
      kawa_error("Player type '{}' shot '{}' has invalid tasks", key.as_view(), shot_id);
      continue;
    }

    auto added = player.add_shot(shot_id, LuaContext::lang_key_or(key, shot["name"]),
                                 LuaContext::lang_key_or(key, shot["spell_name"]),
                                 std::move(*shot_func), std::move(*bomb_func));
    if (!added) {
      kawa_error("Failed to add shot '{}' to player type '{}'", shot_id, key.as_view());
      continue;
    }
    auto& shot_type = **added;
    if (const auto desc = LuaContext::parse_lang_key(key, shot["desc"])) {
      shot_type.desc_key = *desc;
    }
    if (shot["bomb_duration"].valid()) {
      shot_type.bomb_duration = shot.get_or("bomb_duration", shot_type.bomb_duration);
    }
    if (auto portrait = LuaContext::parse_sprite_or_anim(shot["bomb_portrait"])) {
      shot_type.bomb_portrait = *portrait;
    }
    if (shot["setup"].get_type() == sol::type::function) {
      shot_type.setup_task = LuaFuncRef::from_object(shot["setup"]);
    }
    if (shot["stats"].get_type() == sol::type::table) {
      sol::table stats = shot["stats"];
      PlayerStats overrides = player.stats;
      overrides.speed = stats.get_or("speed", overrides.speed);
      overrides.focus_speed = stats.get_or("focus_speed", overrides.focus_speed);
      overrides.hitbox = stats.get_or("hitbox", overrides.hitbox);
      overrides.graze_radius = stats.get_or("graze_radius", overrides.graze_radius);
      overrides.pickup_radius = stats.get_or("pickup_radius", overrides.pickup_radius);
      overrides.poc_line = stats.get_or("poc_line", overrides.poc_line);
      overrides.max_power = stats.get_or("max_power", overrides.max_power);
      overrides.deathbomb_ticks = stats.get_or("deathbomb_ticks", overrides.deathbomb_ticks);
      shot_type.stats_override = overrides;
    }
  }
}
} // namespace kawa
