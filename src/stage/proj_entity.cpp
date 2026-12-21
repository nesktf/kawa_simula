#include "stage/proj_entity.hpp"

namespace kawa {

Projectile::Projectile(create_t, EventHandle killed, EventHandle cleared, DrawLayer layer,
                       const Vec2f32& pos_) :
    _killed(killed), _cleared(cleared), _layer(layer), pos(pos_) {}

EnemyProjectileHandle Projectile::spawn_enemy(container_type& cont, TaskManager& tasks,
                                              const Vec2f32& pos) {
  const auto killed = tasks.create_event();
  const auto cleared = tasks.create_event();
  const auto h = cont.emplace(create_t(), killed, cleared, DrawLayer::Bullet, pos);
  return make_entity_handle<EntityKind::EnemyProjectile>(h);
}

PlayerShotHandle Projectile::spawn_player(container_type& cont, TaskManager& tasks,
                                          const Vec2f32& pos) {
  const auto killed = tasks.create_event();
  const auto cleared = tasks.create_event();
  const auto h = cont.emplace(create_t(), killed, cleared, DrawLayer::Player, pos);
  return make_entity_handle<EntityKind::PlayerShot>(h);
}

} // namespace kawa
