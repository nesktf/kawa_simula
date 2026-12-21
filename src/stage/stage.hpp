#pragma once

#include "stage/enemy_entity.hpp"
#include "stage/entities.hpp"
#include "stage/item_entity.hpp"
#include "stage/player_state.hpp"
#include "stage/proj_entity.hpp"
#include "stage/task_manager.hpp"
#include "stage/visual_entity.hpp"
#include "util/freelist.hpp"

namespace kawa {

struct InputState;
class StageType;

class Stage {
private:
  struct create_t {};

public:
  struct StageEvents {
    EventHandle input_confirm;
    EventHandle player_death;
    EventHandle player_bomb;
    EventHandle pause;
    EventHandle resume;
  };

  struct PendingRemoval {
    EntityHandle handle;
    bool cleared;
  };

public:
  static bool init_stage(Optional<Stage>& stage, ScriptContext& script, const StageType& type,
                         PlayerId player, PlayerShotId player_shot, Difficulty difficulty,
                         u64 seed);

public:
  Stage(create_t, ScriptContext& script, StageId type, Difficulty difficulty, StageEvents&& evs);
  ~Stage();

  KAWA_NO_COPY(Stage);
  KAWA_NO_MOVE(Stage);

public:
  void update(const InputState& input);
  void draw();

public:
  EnemyHandle spawn_enemy(const EnemyType& type, const Vec2f32& pos);
  EnemyProjectileHandle spawn_enemy_projectile(const Vec2f32& pos);
  PlayerShotHandle spawn_player_shot(const Vec2f32& pos);
  ItemHandle spawn_item(const ItemType& type, const Vec2f32& pos);
  VisualSpriteHandle spawn_visual_sprite(const Vec2f32& pos);
  VisualTextHandle spawn_visual_text(const Vec2f32& pos);

public:
  void kill_enemy(EnemyHandle handle);
  void clear_enemy_projectile(EnemyProjectileHandle handle, bool to_items = true);
  void kill_enemy_projectile(EnemyProjectileHandle handle);
  void clear_projectiles(const Optional<Vec2f32>& pos, f32 radius, bool to_items, bool force);
  void kill_player_shot(PlayerShotHandle handle);
  void collect_item(ItemHandle handle);
  void kill_item(ItemHandle handle);
  void kill_visual_sprite(VisualSpriteHandle handle);
  void kill_visual_text(VisualTextHandle handle);
  void signal_player_bomb();
  void collect_all_items();
  void toggle_pause();

public:
  NullRef<Enemy> enemy(EnemyHandle handle) { return _enemies.get(handle.value()); }

  NullRef<const Enemy> enemy(EnemyHandle handle) const { return _enemies.get(handle.value()); }

  NullRef<Projectile> enemy_projectile(EnemyProjectileHandle handle) {
    return _enemy_projectiles.get(handle.value());
  }

  NullRef<const Projectile> enemy_projectile(EnemyProjectileHandle handle) const {
    return _enemy_projectiles.get(handle.value());
  }

  NullRef<Projectile> player_shot(PlayerShotHandle handle) {
    return _player_shots.get(handle.value());
  }

  NullRef<const Projectile> player_shot(PlayerShotHandle handle) const {
    return _player_shots.get(handle.value());
  }

  NullRef<Item> item(ItemHandle handle) { return _items.get(handle.value()); }

  NullRef<const Item> item(ItemHandle handle) const { return _items.get(handle.value()); }

  NullRef<VisualSprite> visual_sprite(VisualSpriteHandle handle) {
    return _visual_sprites.get(handle.value());
  }

  NullRef<const VisualSprite> visual_sprite(VisualSpriteHandle handle) const {
    return _visual_sprites.get(handle.value());
  }

  NullRef<VisualText> visual_text(VisualTextHandle handle) {
    return _visual_texts.get(handle.value());
  }

  NullRef<const VisualText> visual_text(VisualTextHandle handle) const {
    return _visual_texts.get(handle.value());
  }

  bool entity_alive(EntityHandle handle) const noexcept;

  Optional<EnemyHandle> nearest_enemy(const Vec2f32& pos, f32 max_dist) const;
  Vec<EnemyHandle> enemies_in_radius(const Vec2f32& pos, f32 radius) const;

  size_t enemy_count() const noexcept { return _enemies.size(); }

  size_t enemy_projectile_count() const noexcept { return _enemy_projectiles.size(); }

  size_t player_shot_count() const noexcept { return _player_shots.size(); }

  size_t item_count() const noexcept { return _items.size(); }

  size_t visual_sprite_count() const noexcept { return _visual_sprites.size(); }

  size_t visual_text_count() const noexcept { return _visual_texts.size(); }

  void finish() noexcept { _finished = true; }

  bool finished() const noexcept { return _finished; }

public:
  StageViewport viewport() const noexcept { return _viewport; }

  void set_shake_offset(const Vec2f32& offset) noexcept { _viewport.shake_offset = offset; }

  ModId mod_id() const noexcept;

  const StageType& type() const noexcept;

  TaskManager& tasks() const noexcept;

  bool is_paused() const { return _paused; }

  ScriptContext& script() const noexcept { return *_script; }

  const StageEvents& events() const noexcept { return _events; }

  PlayerState& player() noexcept { return _player; }

  Difficulty difficulty() const noexcept { return _difficulty; }

  u64 ticks() const noexcept { return _ticks; }

  u64 seed() const noexcept { return _seed; }

private:
  Ref<ScriptContext> _script;
  StageId _type;
  Difficulty _difficulty;
  StageEvents _events;
  StageViewport _viewport{};
  Vec2f32 _playfield_size{};
  u64 _ticks = 0;
  u64 _seed = 0;
  bool _paused = false;
  bool _finished = false;
  PlayerState _player;
  Freelist<Enemy> _enemies;
  Freelist<Projectile> _enemy_projectiles;
  Freelist<Projectile> _player_shots;
  Freelist<Item> _items;
  Freelist<VisualSprite> _visual_sprites;
  Freelist<VisualText> _visual_texts;
  Vec<PendingRemoval> _pending_removals;
  Vec<EnemyProjectileHandle> _remove_cache;
};

} // namespace kawa
