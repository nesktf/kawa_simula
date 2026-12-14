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

class LuaTask {
public:
  LuaTask(TaskHandle handle, TaskManager& manager);

public:
  void cancel() const;
  bool is_alive() const;
  const char* status() const;

  sol::object bind(sol::object entity) const;
  void defer(sol::protected_function fn) const;

  sol::object events() const;
  sol::object name() const;
  void set_name(std::string_view name) const;

public:
  TaskHandle handle() const noexcept { return _handle; }

private:
  TaskHandle _handle;
  Ref<TaskManager> _manager;
};

class LuaEvent {
public:
  LuaEvent(EventHandle handle, TaskManager& manager);

public:
  void signal(sol::variadic_args args) const;
  void signal_once(sol::variadic_args args) const;
  void cancel() const;
  bool is_signaled() const;
  u32 signal_count() const;

public:
  EventHandle handle() const noexcept { return _handle; }

private:
  EventHandle _handle;
  Ref<TaskManager> _manager;
};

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

class LuaEnemy : public LuaEntity {
public:
  LuaEnemy(Stage& stage, EnemyHandle handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;

  f32 hp() const;
  void set_hp(f32 value) const;
  f32 max_hp() const;

  void set_sprite(SpriteOrAnim sprite) const;
  void set_movement(const MovementState& movement) const;
  void kill() const;

  sol::table events() const;

private:
  Enemy& _get() const;
};

class LuaProjectile : public LuaEntity {
public:
  LuaProjectile(Stage& stage, const EntityHandle& handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  Vec2f32& scale() const;
  void set_scale(const Vec2f32& value) const;
  f32 rot() const;
  void set_rot(f32 value) const;
  f32 ang_speed() const;
  void set_ang_speed(f32 value) const;
  u32 color() const;
  void set_color(u32 value) const;
  u64 age() const;

  void set_sprite(SpriteOrAnim sprite) const;
  void set_movement(const MovementState& movement) const;
  void clear(sol::optional<bool> to_items) const;
  void kill() const;

  sol::table events() const;

private:
  Projectile& _get() const;
};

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

class LuaVisualSprite : public LuaEntity {
public:
  LuaVisualSprite(Stage& stage, const EntityHandle& handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  Vec2f32& scale() const;
  void set_scale(const Vec2f32& value) const;
  f32 rot() const;
  void set_rot(f32 value) const;
  f32 ang_speed() const;
  void set_ang_speed(f32 value) const;
  u32 color() const;
  void set_color(u32 value) const;
  f32 alpha() const;
  void set_alpha(f32 value) const;
  bool visible() const;
  void set_visible(bool value) const;

  void set_sprite(SpriteOrAnim sprite) const;
  void set_movement(const MovementState& movement) const;
  void show() const;
  void hide() const;
  void kill() const;

  sol::table events() const;

private:
  VisualSprite& _get() const;
};

class LuaVisualText : public LuaEntity {
public:
  LuaVisualText(Stage& stage, const EntityHandle& handle) noexcept;

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  Vec2f32& scale() const;
  void set_scale(const Vec2f32& value) const;
  f32 rot() const;
  void set_rot(f32 value) const;
  u32 color() const;
  void set_color(u32 value) const;
  f32 alpha() const;
  void set_alpha(f32 value) const;
  bool visible() const;
  void set_visible(bool value) const;
  std::string text() const;
  void set_text(std::string_view text) const;

  void show() const;
  void hide() const;
  void kill() const;

  sol::table events() const;

private:
  VisualText& _get() const;
};

class LuaPlayer {
public:
  LuaPlayer(Stage& stage) noexcept;

public:
  static LuaPlayer current_player(sol::this_state s);

public:
  Vec2f32& pos() const;
  void set_pos(const Vec2f32& value) const;
  Vec2f32 vel() const;
  f32 focus_delta() const;
  bool is_focused() const;
  bool is_shooting() const;
  bool is_bombing() const;
  int lives() const;
  int bombs() const;
  f32 power() const;
  u64 score() const;
  u64 graze() const;
  u32 invuln_ticks() const;

  void set_invuln(u64 ticks) const;
  void add_score(u64 amount) const;
  void add_power(u64 amount) const;
  bool is_alive() const;
  sol::table events() const;

private:
  PlayerState& _get() const;

private:
  Ref<Stage> _stage;
};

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

private:
  Ref<Stage> _stage;
};

class LuaBoss {};

class LuaBossUnit {};

} // namespace kawa
