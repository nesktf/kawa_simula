#pragma once

#include "script/context.hpp"

#include "stage/stage.hpp"

#include "util/rng.hpp"

#include "package/lang_store.hpp"
#include "package/save_store.hpp"

#include <sol/sol.hpp>
#include <zzip/zzip.h>

namespace kawa {

struct RegistrationEntry {
  enum Type {
    TYPE_ENEMY = 0,
    TYPE_ITEM,
    TYPE_LASER,
    TYPE_BOSS,
    TYPE_PLAYER,
    TYPE_STAGE,
    TYPE_SPELLCARD,
    TYPE_STORY,
  };

  Type type;
  NamespacedKey id;
  sol::table args;
};

class LuaContext {
private:
  friend ScriptContext;

public:
  using EnvMap = std::unordered_map<ModId, sol::environment, ModId::Hash>;

public:
  static void register_task_api(LuaContext& ctx);
  static void register_draw_api(LuaContext& ctx);

  static void register_boss(const NamespacedKey& id, sol::table args);
  static void register_player(const NamespacedKey& id, sol::table args);
  static void register_item(const NamespacedKey& id, sol::table args);
  static void register_enemy(const NamespacedKey& id, sol::table args);
  static void register_laser(const NamespacedKey& id, sol::table args);
  static void register_stage(const NamespacedKey& id, sol::table args);
  static void register_story(const NamespacedKey& id, sol::table args);
  static void register_spell(const NamespacedKey& id, sol::table args);

  static Optional<Vec2f32> parse_vec2(sol::object obj);
  static Optional<Cmplxf32> parse_cmplx(sol::object obj);
  static Optional<SpriteOrAnim> parse_sprite_or_anim(sol::object obj);
  static Optional<FontId> parse_font(sol::object obj);
  static Optional<NamespacedKey> resolve_key(const Stage& stage, std::string_view id);
  static void append_args(sol::variadic_results& out, sol::variadic_args args);
  static DrawLayer parse_layer(sol::optional<std::string_view> name);
  static BlendMode parse_blend(sol::optional<std::string_view> name);
  static Vec2f32 parse_scale(sol::object obj, Vec2f32 def = {1.f, 1.f});
  static Optional<LangKey> parse_lang_key(const NamespacedKey& id, sol::object obj);
  static LangKey lang_key_or(const NamespacedKey& id, sol::object obj);

  // this is null because a mod could try to remove it, so we need to be careful!!!
  static NullRef<LuaContext> ref_from_lua(sol::state_view lua);

public:
  LuaContext(LangStore& lang, SaveStore& save);

public:
  void init_stage(PlayerState& player, Stage& stage, u64 rng_seed);

public:
  bool mod_exists(const ModId& id) { return _envs.contains(id); }

  sol::state_view lua() { return _lua; }

  LangStore& lang() { return _lang; }

  SaveStore& save() { return _save; }

  RNGEngine& rng() { return _rng; }

  TaskManager& tasks() { return _tasks; }

  NullRef<Stage> stage() const { return _stage; }

private:
  sol::state _lua; // has to be the first member!!!!!
  TaskManager _tasks;
  Ref<LangStore> _lang;
  Ref<SaveStore> _save;
  EnvMap _envs;
  RNGEngine _rng;
  NullRef<PlayerState> _player;
  NullRef<Stage> _stage;
};

struct LuaSpriteRef {
  SpriteId id = SPRITE_ID_DEFAULT;
};

struct LuaAnimRef {
  AnimId id = ANIM_ID_DEFAULT;
};

struct LuaFontRef {
  FontId id = FONT_ID_DEFAULT;
};

class MovementState;

class LuaEntity {
public:
  LuaEntity(Stage& stage, const EntityHandle& handle) noexcept : _stage(stage), _handle(handle) {}

public:
  EntityHandle handle() const noexcept { return _handle; }

  Stage& stage() const noexcept { return *_stage; }

  bool is_alive() const;

protected:
  Ref<Stage> _stage;
  EntityHandle _handle;
};

class LuaBoss {};

class LuaBossUnit {};

} // namespace kawa
