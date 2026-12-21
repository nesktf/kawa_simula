#include "script/stage_api.hpp"

#include "model/registry.hpp"
#include "model/stage_type.hpp"
#include "script/enemy_api.hpp"
#include "util/logger.hpp"

#include <sol/sol.hpp>

#include <string>

namespace kawa {

LuaStage::LuaStage(Stage& stage) noexcept : _stage(stage) {}

LuaStage LuaStage::current_stage(sol::this_state s) {
  sol::state_view lua(s);
  auto* ctx = LuaContext::ref_from_lua(lua);
  if (!ctx || !ctx->stage()) {
    throw sol::error("no active stage");
  }
  return LuaStage{*ctx->stage()};
}

f32 LuaStage::width() const {
  return _stage->viewport().playfield_size.x;
}

f32 LuaStage::height() const {
  return _stage->viewport().playfield_size.y;
}

Vec2f32 LuaStage::center() const {
  return Vec2f32{};
}

u32 LuaStage::ticks() const {
  return static_cast<u32>(_stage->ticks());
}

Difficulty LuaStage::difficulty() const {
  return _stage->difficulty();
}

StageViewport LuaStage::viewport() const {
  return _stage->viewport();
}

Rect LuaStage::bounds(sol::optional<f64> margin) const {
  const f32 m = static_cast<f32>(margin.value_or(0.0));
  const f32 hw = width() * 0.5f - m;
  const f32 hh = height() * 0.5f - m;
  return Rect{-hw, -hh, hw, hh};
}

bool LuaStage::in_bounds(sol::object pos, sol::optional<f64> margin) const {
  const auto p = LuaContext::parse_vec2(pos);
  if (!p) {
    return false;
  }
  const auto b = bounds(margin);
  return p->x >= b.left && p->x <= b.right && p->y >= b.top && p->y <= b.bottom;
}

void LuaStage::shake(f64 strength) const {
  _stage->set_shake_offset(Vec2f32{static_cast<f32>(strength), 0.f});
}

void LuaStage::clear_hazards(sol::optional<sol::table> opts) const {
  const bool bullets = opts ? opts->get_or("bullets", true) : true;
  const bool to_items = opts ? opts->get_or("to_items", true) : true;
  const bool force = opts ? opts->get_or("force", false) : false;
  Optional<Vec2f32> center;
  f32 radius = 0.f;
  if (opts) {
    center = LuaContext::parse_vec2((*opts)["pos"]);
    radius = (*opts).get_or("radius", 0.f);
  }
  if (bullets) {
    _stage->clear_projectiles(center, radius, to_items, force);
  }
}

void LuaStage::bookmark(std::string_view name) const {
  KAWA_UNUSED(name);
}

void LuaStage::show_title(sol::optional<std::string_view> title,
                          sol::optional<std::string_view> subtitle) const {
  KAWA_UNUSED(title);
  KAWA_UNUSED(subtitle);
}

void LuaStage::finish() const {
  _stage->finish();
}

void LuaStage::clear_lasers(sol::optional<sol::table> opts) const {
  const bool to_items = opts ? opts->get_or("to_items", true) : true;
  const bool force = opts ? opts->get_or("force", false) : false;
  Optional<Vec2f32> center;
  f32 radius = 0.f;
  if (opts) {
    center = LuaContext::parse_vec2((*opts)["pos"]);
    radius = (*opts).get_or("radius", 0.f);
  }
  _stage->clear_lasers(center, radius, to_items, force);
}

void LuaStage::clear_projs(sol::optional<sol::table> opts) const {
  const bool to_items = opts ? opts->get_or("to_items", true) : true;
  const bool force = opts ? opts->get_or("force", false) : false;
  Optional<Vec2f32> center;
  f32 radius = 0.f;
  if (opts) {
    center = LuaContext::parse_vec2((*opts)["pos"]);
    radius = (*opts).get_or("radius", 0.f);
  }
  _stage->clear_projectiles(center, radius, to_items, force);
}

sol::object LuaStage::nearest_enemy(sol::object pos_obj, sol::optional<f64> max_dist) const {
  const auto pos = LuaContext::parse_vec2(pos_obj);
  if (!pos) {
    return sol::nil;
  }
  const f32 max_d = static_cast<f32>(max_dist.value_or(1e30));
  const auto handle = _stage->nearest_enemy(*pos, max_d);
  if (!handle) {
    return sol::nil;
  }
  return sol::make_object(_stage->tasks().lua(), LuaEnemy{*_stage, *handle});
}

sol::table LuaStage::enemies_in_radius(sol::object pos_obj, f64 radius) const {
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  if (const auto pos = LuaContext::parse_vec2(pos_obj)) {
    Vec<EnemyHandle> enemies;
    _stage->enemies_in_radius(enemies, *pos, static_cast<f32>(radius));

    for (const auto& handle : enemies) {
      out.add(LuaEnemy{*_stage, handle});
    }
  }
  return out;
}

sol::object LuaStage::get_boss() const {
  return sol::nil;
}

void LuaStage::collect_all_items() const {
  _stage->collect_all_items();
}

void LuaContext::register_stage(const NamespacedKey& id, sol::table args) {
  if (!args["timeline"].valid() || !args["timeline"].is<sol::protected_function>()) {
    kawa_error("Stage type '{}' has no timeline function", id.as_view());
    return;
  }
  auto timeline = LuaFuncRef::from_object(args["timeline"]);
  if (!timeline) {
    kawa_error("Stage type '{}' has an invalid timeline", id.as_view());
    return;
  }

  Optional<NamespacedKey> bgm_key;
  if (args["bgm"].get_type() == sol::type::string) {
    bgm_key = NamespacedKey::resolve(id.mod_id(), args["bgm"].get<std::string>());
    if (!bgm_key) {
      kawa_error("Stage type '{}' has an invalid bgm key", id.as_view());
      return;
    }
  }

  auto result = EntityRegistry::register_stage(id, LuaContext::lang_key_or(id, args["name"]),
                                               std::move(*timeline));
  if (!result) {
    kawa_error("Failed to register stage type '{}'", id.as_view());
    return;
  }
  auto& stage = **result;

  if (const auto desc = LuaContext::parse_lang_key(id, args["desc"])) {
    stage.desc_key = *desc;
  }
  if (bgm_key) {
    stage.bgm_key = *bgm_key;
  }
  if (const auto size = LuaContext::parse_vec2(args["playfield_size"])) {
    stage.playfield_size = *size;
  }
  if (const auto pos = LuaContext::parse_vec2(args["viewport_pos"])) {
    stage.viewport_pos = *pos;
  }
  if (const auto scale = LuaContext::parse_vec2(args["viewport_scale"])) {
    stage.viewport_scale = *scale;
  }
  if (args["practice_setup"].valid() && args["practice_setup"].is<sol::protected_function>()) {
    stage.practice_setup = LuaFuncRef::from_object(args["practice_setup"]);
  }
}

namespace {

Optional<NamespacedKey> existing_stage_key(const NamespacedKey& id, sol::object obj) {
  if (obj.get_type() != sol::type::string) {
    return nullopt;
  }
  const auto key = NamespacedKey::resolve(id.mod_id(), obj.as<std::string>());
  if (!key || !EntityRegistry::find_stage_id(*key)) {
    return nullopt;
  }
  return key;
}

} // namespace

void LuaContext::register_story(const NamespacedKey& id, sol::table args) {
  const auto stages = args.get<sol::optional<sol::table>>("stages");
  if (!stages || stages->empty()) {
    kawa_error("Story type '{}' has no stages", id.as_view());
    return;
  }
  if (stages->size() > StoryType::MAX_STORY_STAGES) {
    kawa_error("Story type '{}' has too many stages", id.as_view());
    return;
  }

  Vec<NamespacedKey> stage_keys;
  for (size_t i = 1; i <= stages->size(); ++i) {
    const auto stage = existing_stage_key(id, (*stages)[i]);
    if (!stage) {
      kawa_error("Story type '{}' references an unknown stage", id.as_view());
      return;
    }
    stage_keys.push_back(*stage);
  }

  auto extra = existing_stage_key(id, args["extra"]);
  if (args["extra"].valid() && args["extra"].get_type() != sol::type::nil && !extra) {
    kawa_error("Story type '{}' references an unknown extra stage", id.as_view());
    return;
  }
  auto phantasm = existing_stage_key(id, args["phantasm"]);
  if (args["phantasm"].valid() && args["phantasm"].get_type() != sol::type::nil && !phantasm) {
    kawa_error("Story type '{}' references an unknown phantasm stage", id.as_view());
    return;
  }

  auto result = EntityRegistry::register_story(id, LuaContext::lang_key_or(id, args["name"]),
                                               stage_keys.front());
  if (!result) {
    kawa_error("Failed to register story type '{}'", id.as_view());
    return;
  }
  auto& story = **result;
  if (const auto desc = LuaContext::parse_lang_key(id, args["desc"])) {
    story.desc_key = *desc;
  }
  for (size_t i = 1; i < stage_keys.size(); ++i) {
    if (!story.add_stage(stage_keys[i])) {
      kawa_error("Story type '{}' has too many stages", id.as_view());
      return;
    }
  }
  if (extra) {
    story.extra_stage = *extra;
  }
  if (phantasm) {
    story.phantasm_stage = *phantasm;
  }
}

} // namespace kawa
