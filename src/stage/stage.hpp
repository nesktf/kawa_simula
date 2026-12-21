#pragma once

#include "stage/enemy_entity.hpp"
#include "stage/entities.hpp"
#include "stage/item_entity.hpp"
#include "stage/laser_entity.hpp"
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

  class EntityState {
  public:
    template<EntityKind Kind>
    const Freelist<EntityMapper_t<Kind>>& get_list() const noexcept {
      if constexpr (Kind == EntityKind::Enemy) {
        return enemies;
      } else if constexpr (Kind == EntityKind::EnemyProjectile) {
        return enemy_projectiles;
      } else if constexpr (Kind == EntityKind::PlayerShot) {
        return player_shots;
      } else if constexpr (Kind == EntityKind::Item) {
        return items;
      } else if constexpr (Kind == EntityKind::VisualSprite) {
        return visual_sprites;
      } else if constexpr (Kind == EntityKind::VisualText) {
        return visual_texts;
      } else if constexpr (Kind == EntityKind::LaserLine) {
        return laser_lines;
      } else if constexpr (Kind == EntityKind::CurvyLaser) {
        return curvy_lasers;
      } else /*if constexpr (Kind == EntityKind::ParametricLaser)*/ {
        static_assert(Kind == EntityKind::ParametricLaser);
        return parametric_lasers;
      }
    }

    template<EntityKind Kind>
    Freelist<EntityMapper_t<Kind>>& get_list() noexcept {
      return const_cast<Freelist<EntityMapper_t<Kind>>&>(
        std::as_const(*this).template get_list<Kind>());
    }

    template<EntityKind Kind, typename Fn = decltype([] {})>
    bool kill(TypedHandle<Kind> h, bool clear = false, Fn&& on_death = {}) {
      auto* ent = get_list<Kind>().get(h.value());
      const bool can_remove = ent && !ent->dead;
      if (can_remove) {
        if constexpr (std::is_invocable_v<Fn, decltype(*ent), decltype(h)>) {
          on_death(*ent, h);
        } else if constexpr (std::is_invocable_v<Fn, decltype(*ent)>) {
          on_death(*ent);
        } else {
          on_death();
        }
        ent->dead = true;
        pending_removals.emplace_back(h, clear);
      }
      return can_remove;
    }

  public:
    PlayerState player;
    Freelist<Enemy> enemies;
    Freelist<Projectile> enemy_projectiles;
    Freelist<Projectile> player_shots;
    Freelist<Item> items;
    Freelist<VisualSprite> visual_sprites;
    Freelist<VisualText> visual_texts;
    Freelist<LaserLine> laser_lines;
    Freelist<CurvyLaser> curvy_lasers;
    Freelist<ParametricLaser> parametric_lasers;
    Vec<PendingRemoval> pending_removals;
    Vec<EnemyProjectileHandle> remove_cache;
    Vec<EntityHandle> laser_remove_cache;
    Vec<Vec2f32> laser_sample_cache;
  };

public:
  Stage(ScriptContext& script, const StageType& type, const PlayerType& player_type,
        PlayerShotId player_shot, Difficulty difficulty, u64 seed);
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
  LaserLineHandle spawn_laser_line(const Vec2f32& a, const Vec2f32& b);
  CurvyLaserHandle spawn_curvy_laser(const Vec2f32& pos, u32 length_ticks);
  ParametricLaserHandle spawn_parametric_laser(const Vec2f32& pos, LaserRule&& rule);

public:
  void collect_item(ItemHandle handle);
  void clear_enemy_projectile(EnemyProjectileHandle handle, bool to_items = true);
  void clear_projectiles(const Optional<Vec2f32>& pos, f32 radius, bool to_items, bool force);
  void clear_laser_line(LaserLineHandle handle, bool to_items = true);
  void clear_curvy_laser(CurvyLaserHandle handle, bool to_items = true);
  void clear_parametric_laser(ParametricLaserHandle handle, bool to_items = true);
  void clear_lasers(const Optional<Vec2f32>& pos, f32 radius, bool to_items, bool force);
  void signal_player_bomb();
  void collect_all_items();
  void toggle_pause();
  Optional<EnemyHandle> nearest_enemy(const Vec2f32& pos, f32 max_dist) const;
  u32 enemies_in_radius(Vec<EnemyHandle>& out, const Vec2f32& pos, f32 radius) const;
  bool entity_alive_any(EntityHandle handle) const noexcept;

public:
  template<EntityKind Kind>
  NullRef<const EntityMapper_t<Kind>> entity_at(TypedHandle<Kind> h) const noexcept {
    return _entities.template get_list<Kind>().get(h.value());
  }

  template<EntityKind Kind>
  NullRef<EntityMapper_t<Kind>> entity_at(TypedHandle<Kind> h) noexcept {
    return _entities.template get_list<Kind>().get(h.value());
  }

  template<EntityKind Kind>
  size_t entity_count() const noexcept {
    return _entities.template get_list<Kind>().size();
  }

  template<EntityKind Kind>
  bool kill_entity(TypedHandle<Kind> h) {
    return _entities.kill(h);
  }

  template<EntityKind Kind>
  bool entity_alive(TypedHandle<Kind> handle) const noexcept {
    return _entities.template get_list<Kind>().has(handle.value());
  }

public:
  ModId mod_id() const noexcept;

  const StageType& type() const noexcept;

  TaskManager& tasks() const noexcept;

  StageViewport viewport() const noexcept { return _viewport; }

  void set_shake_offset(const Vec2f32& offset) noexcept { _viewport.shake_offset = offset; }

  void finish() noexcept { _finished = true; }

  bool finished() const noexcept { return _finished; }

  bool is_paused() const { return _paused; }

  ScriptContext& script() const noexcept { return *_script; }

  const StageEvents& events() const noexcept { return _events; }

  PlayerState& player() noexcept { return _entities.player; }

  Difficulty difficulty() const noexcept { return _difficulty; }

  u64 ticks() const noexcept { return _ticks; }

  u64 seed() const noexcept { return _seed; }

private:
  Ref<ScriptContext> _script;
  EntityState _entities;
  StageId _type;
  Difficulty _difficulty;
  StageEvents _events;
  StageViewport _viewport;
  Vec2f32 _playfield_size;
  u64 _ticks;
  u64 _seed;
  bool _paused;
  bool _finished;
};

} // namespace kawa
