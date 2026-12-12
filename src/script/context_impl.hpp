#pragma once

#include "script/context.hpp"

#include "stage/task_manager.hpp"

#include "util/rng.hpp"

#include "package/lang_store.hpp"
#include "package/save_store.hpp"

#include <sol/sol.hpp>
#include <zzip/zzip.h>

namespace kawa {

class PlayerEntity;
class Stage;

class LuaContext {
private:
  friend ScriptContext;

public:
  using EnvMap = std::unordered_map<ModId, sol::environment, ModId::Hash>;

public:
  static void register_task_api(LuaContext& ctx);
  static void register_player_api(LuaContext& ctx);
  static void register_boss_api(LuaContext& ctx);
  static void register_item_api(LuaContext& ctx);
  static void register_enemy_api(LuaContext& ctx);
  static void register_projectile_api(LuaContext& ctx);
  static void register_laser_api(LuaContext& ctx);
  static void register_stage_api(LuaContext& ctx);
  static void register_draw_api(LuaContext& ctx);

  static Optional<Vec2f32> parse_vec2(sol::object obj);
  static Optional<Cmplxf32> parse_cmplx(sol::object obj);

  static NullRef<LuaContext> ref_from_lua(sol::state_view lua);

public:
  LuaContext(LangStore& lang, SaveStore& save);

public:
  void init_stage(PlayerEntity& player, Stage& stage, u64 rng_seed);

public:
  bool mod_exists(const ModId& id) { return _envs.contains(id); }

  sol::state_view lua() { return _lua; }

  LangStore& lang() { return _lang; }

  SaveStore& save() { return _save; }

  RNGEngine& rng() { return _rng; }

  TaskManager& tasks() { return _tasks; }

private:
  sol::state _lua; // has to be the first member!!!!!
  TaskManager _tasks;
  Ref<LangStore> _lang;
  Ref<SaveStore> _save;
  EnvMap _envs;
  RNGEngine _rng;
  NullRef<PlayerEntity> _player;
  NullRef<Stage> _stage;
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

  EventHandle handle() const noexcept { return _handle; }

private:
  EventHandle _handle;
  Ref<TaskManager> _manager;
};

class LuaLaserLine {
public:
  LuaLaserLine(EntityHandle h);

public:
  void set_endpoints(sol::object a, sol::object b) const;
  void set_pos_angle(sol::object pos, f64 angle, sol::optional<f64> length) const;
  void clear(sol::optional<bool> to_item) const;
  void kill() const;
  bool is_alive() const;

public:
  Vec2f32 pos() const;
  f64 width() const;
  u32 color() const;
  bool collision_active() const;
  u64 age() const;
  sol::table events() const;

private:
  EntityHandle _h;
};

class LuaCurvyLaser {
public:
  LuaCurvyLaser(EntityHandle h);

public:
  void set_movement(const MovementState& m) const;
  void clear(sol::optional<bool> to_item) const;
  void kill() const;
  bool is_alive() const;

public:
  Vec2f32 pos() const;
  f64 width() const;
  u32 color() const;
  bool collision_active() const;
  u64 age() const;
  sol::table events() const;

private:
  EntityHandle _h;
};

class LuaParametricLaser {
public:
  LuaParametricLaser(EntityHandle h);

public:
  Vec2f32 pos_at(f64 t) const;
  void clear(sol::optional<bool> to_item) const;
  void kill() const;
  bool is_alive() const;

public:
  Vec2f32 pos() const;
  f64 width() const;
  f64 speed() const;
  f64 timeshift() const;
  u32 color() const;
  bool collision_active() const;
  u64 age() const;
  sol::table events() const;

private:
  EntityHandle _h;
};

class LuaProjectile {};

class LuaEnemy {
public:
  LuaEnemy(EntityHandle h);

public:
  void set_sprite(SpriteOrAnim sprite) const;
  void set_movement(const MovementState& m) const;
  void kill() const;
  bool is_alive() const;

private:
  EntityHandle _h;
};

// TODO: boss interface
class LuaBoss {};

class LuaBossUnit {};

class LuaItem {
public:
  LuaItem(EntityHandle h);

public:
  void set_sprite(SpriteOrAnim sprite) const;
  void set_movement(const MovementState& m) const;
  void magnet_to_player(sol::optional<f64> speed) const;
  void kill() const;
  bool is_alive() const;

private:
  EntityHandle _h;
};

class LuaVisualSprite {
public:
  void set_sprite(SpriteOrAnim sprite) const;
  void set_movement(const MovementState& m) const;
  void show() const;
  void hide() const;
  void kill() const;
  bool is_alive() const;
};

class LuaVisualText {
public:
  void set_text(std::string_view text);
  LuaTask transform(sol::table opts) const;
  void show() const;
  void hide() const;
  void kill() const;
  bool is_alive() const;
};

class LuaPlayer {
public:
  static void register_player(std::string_view id, sol::table args);
  static LuaPlayer current_player(sol::this_state s);

public:
  void set_invuln(u64 ticks) const;
  void add_score(u64 amount) const;
  void add_power(u64 amount) const;
  bool is_alive() const;
};

class LuaStage {
public:
  static void register_story(std::string_view id, sol::table args);
  static void register_stage(std::string_view id, sol::table args);
  static LuaStage current_stage(sol::this_state s);

public:
  Rect bounds(sol::optional<f64> margin) const;
  bool in_bounds(sol::object pos, sol::optional<f64> margin) const;
  void shake(f64 strength) const;
  void clear_hazars(sol::table opts) const;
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
  LuaLaserLine spawn_laser_line(sol::table args) const;
  LuaCurvyLaser spawn_laser_curvy(sol::table args) const;
  LuaParametricLaser spawn_laser_parametric(sol::table args) const;
  LuaProjectile spawn_proj(sol::table args) const;
  sol::table spawn_proj_n(u32 n, sol::protected_function spawner) const;
  LuaEnemy spawn_enemy(std::string_view id, sol::variadic_args vargs) const;
  LuaBoss spawn_boss(std::string id, sol::variadic_args vargs) const;
  LuaProjectile spawn_shot(sol::table args) const;
  LuaProjectile spawn_shot_n(u32 n, sol::protected_function spawner) const;
  LuaItem spawn_item(sol::string_view id, sol::object pos, sol::variadic_args vargs) const;
  sol::table spawn_items(sol::object pos, sol::table counts) const;
  LuaVisualSprite spawn_particle(sol::table args) const;
  sol::table spawn_particle_n(u32 n, sol::protected_function spawner) const;
  LuaVisualSprite spawn_sprite(sol::table args) const;
  LuaVisualText spawn_text(sol::table args) const;
};

} // namespace kawa
