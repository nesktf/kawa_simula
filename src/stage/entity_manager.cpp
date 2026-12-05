#include "stage/entity_manager.hpp"

#include "entity/registry.hpp"

#include "script/boss_api.hpp"
#include "script/enemy_api.hpp"
#include "script/entity_api.hpp"
#include "script/item_api.hpp"
#include "script/laser_api.hpp"
#include "script/player_api.hpp"
#include "script/proj_api.hpp"
#include "util/logger.hpp"

namespace kawa {

void StageEntity::spawn_n_proj(EntityManager& manager, u32 count, Vec<EntityHandle>& handles,
                               const Vec2f32& pos) {
  KAWA_UNUSED(manager);
  KAWA_UNUSED(count);
  KAWA_UNUSED(handles);
  KAWA_UNUSED(pos);
  kawa_todo("Spawn n projectiles");
}

EntityHandle StageEntity::spawn(EntityManager& manager, u32 id, StageEntityType type,
                                const Vec2f32& pos, const MovementState& movement) {
  KAWA_UNUSED(manager);
  KAWA_UNUSED(id);
  KAWA_UNUSED(type);
  KAWA_UNUSED(pos);
  KAWA_UNUSED(movement);
  kawa_todo("Spawn entity");
  return EntityHandle::null();
}

StageEntity::StageEntity(create_t, u32 spawn_time, EntityData&& data, const Vec2f32& pos_,
                         const MovementState& movement_) noexcept :
    _spawn_time(spawn_time), _data(std::move(data)), pos(pos_), movement(movement_) {}

ran::Mat4f32 StageEntity::transform() const {
  kawa_todo("Entity transform");
  return ran::Mat4f32::identity();
}

EntityManager::EntityManager() : _ticks(), _entities(), _state_queue(), _render_cache() {}

void EntityManager::clear() {
  _ticks = 0;
  _entities.clear();
  while (!_state_queue.empty()) {
    _state_queue.pop();
  }
}

namespace {

template<typename T>
struct HandleSelector;

template<>
struct HandleSelector<StageEntity::ProjectileData> {
  using type = LuaProjectileWrapper;
};

template<>
struct HandleSelector<StageEntity::BossData> {
  using type = LuaBossWrapper;
};

template<>
struct HandleSelector<StageEntity::EnemyData> {
  using type = LuaEnemyWrapper;
};

template<>
struct HandleSelector<StageEntity::ItemData> {
  using type = LuaItemWrapper;
};

template<>
struct HandleSelector<StageEntity::LaserData> {
  using type = LuaLaserWrapper;
};

} // namespace

void EntityManager::update(PlayerEntity& player) {
  KAWA_UNUSED(player);

  const size_t max_state_updates = _state_queue.size();
  size_t state_updates = 0;
  while (state_updates < max_state_updates) {
    auto upd = _state_queue.front();
    _state_queue.pop();
    auto ent = entity_at(upd.entity);
    if (!ent) {
      continue;
    }
    kawa_assert(upd.handler.valid());
    kawa_assert(upd.handler.runnable());
    const auto result = ent->visit([&]<typename T>(T& ent_data) -> sol::protected_function_result {
      KAWA_UNUSED(ent_data);
      typename HandleSelector<T>::type wrapper(*this, upd.entity);
      return upd.handler(wrapper);
    });
    if (!result) {
      sol::error err = result;
      kawa_error("Entity coroutine error: {}", err.what());
      continue;
    }
    const auto status = upd.handler.status();
    if (status == sol::call_status::yielded) {
      // add the handler to the end again if it hasn't returned yet
      _state_queue.push(std::move(upd));
    }
  }

  _render_cache.clear();
  _entities.for_each([&](StageEntity& ent, EntityHandle h) {
    KAWA_UNUSED(h);
    ent.movement.update_pos(ent.pos);
    _render_cache.emplace_back(ent.transform());
  });

  ++_ticks;
}

NullRef<StageEntity> EntityManager::entity_at(EntityHandle h) {
  auto ent = _entities.get(h);
  // TODO: check if the entity is alive
  if (!ent) {
    return nullptr;
  }
  return ent;
}

NullRef<const StageEntity> EntityManager::entity_at(EntityHandle h) const {
  auto ent = _entities.get(h);
  // TODO: check if the entity is alive
  if (!ent) {
    return nullptr;
  }
  return ent;
}

} // namespace kawa
