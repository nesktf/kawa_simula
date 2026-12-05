#pragma once

#include "entity/entity_movement.hpp"
#include "stage/player_entity.hpp"
#include "util/freelist.hpp"

#include <ranmath/ran.hpp>
#include <sol/sol.hpp>

#include <queue>
#include <variant>

namespace kawa {

class EntityManager;
using EntityHandle = FreelistHandle;

enum class StageEntityType {
  Projectile = 0,
  Boss,
  Enemy,
  Item,
  Laser,
};

class StageEntity {
private:
  struct create_t {};

public:
  struct ProjectileData {};

  struct BossData {};

  struct EnemyData {};

  struct ItemData {};

  struct LaserData {};

  using EntityData = std::variant<ProjectileData, BossData, EnemyData, ItemData, LaserData>;

public:
  static void spawn_n_proj(EntityManager& manager, u32 count, Vec<EntityHandle>& handles,
                           const Vec2f32& pos);

  static EntityHandle spawn(EntityManager& manager, u32 id, StageEntityType type,
                            const Vec2f32& pos, const MovementState& movement = {});

public:
  StageEntity(create_t, u32 spawn_time, EntityData&& data, const Vec2f32& pos,
              const MovementState& movement) noexcept;

public:
  ran::Mat4f32 transform() const;

public:
  template<typename Fn>
  auto visit(Fn&& func) {
    return std::visit(std::forward<Fn>(func), _data);
  }

  template<typename Fn>
  auto visit(Fn&& func) const {
    return std::visit(std::forward<Fn>(func), _data);
  }

  NullRef<ProjectileData> proj_data() noexcept { return std::get_if<ProjectileData>(&_data); }

  NullRef<const ProjectileData> proj_data() const noexcept {
    return std::get_if<ProjectileData>(&_data);
  }

  NullRef<BossData> boss_data() noexcept { return std::get_if<BossData>(&_data); }

  NullRef<const BossData> boss_data() const noexcept { return std::get_if<BossData>(&_data); }

  NullRef<EnemyData> enemy_data() noexcept { return std::get_if<EnemyData>(&_data); }

  NullRef<const EnemyData> enemy_data() const noexcept { return std::get_if<EnemyData>(&_data); }

  NullRef<ItemData> item_data() noexcept { return std::get_if<ItemData>(&_data); }

  NullRef<const ItemData> item_data() const noexcept { return std::get_if<ItemData>(&_data); }

  NullRef<LaserData> laser_data() noexcept { return std::get_if<LaserData>(&_data); }

  NullRef<const LaserData> laser_data() const noexcept { return std::get_if<LaserData>(&_data); }

  StageEntityType type() const noexcept { return static_cast<StageEntityType>(_data.index()); }

private:
  u32 _spawn_time;
  EntityData _data;

public:
  Vec2f32 pos;
  MovementState movement{};
  Vec2f32 scale{};
  f32 rot{}, ang_speed{};
};

class EntityManager {
public:
  friend class StageEntity;

  struct StateHandler {
    sol::coroutine handler;
    EntityHandle entity;
  };

  struct EntityRenderData {
    ran::Mat4f32 transform;
    // TODO: add sprites, colors, etc.
  };

public:
  EntityManager();

public:
  void clear();
  void update(PlayerEntity& player);

  NullRef<StageEntity> entity_at(EntityHandle h);
  NullRef<const StageEntity> entity_at(EntityHandle h) const;

public:
  Span<const EntityRenderData> render_data() const noexcept {
    return {_render_cache.data(), _render_cache.size()};
  }

private:
  u32 _ticks;
  Freelist<StageEntity> _entities;
  std::queue<StateHandler> _state_queue;
  Vec<EntityRenderData> _render_cache;
};

} // namespace kawa
