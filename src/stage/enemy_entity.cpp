#include "stage/enemy_entity.hpp"

#include "model/entity_type.hpp"
#include "model/registry.hpp"

namespace kawa {

Enemy::Enemy(create_t, EnemyId type, EventHandle killed, const Vec2f32& pos_) :
    _type(type), _killed(killed), pos(pos_) {}

EnemyHandle Enemy::spawn(container_type& cont, TaskManager& tasks, const EnemyType& type,
                         const Vec2f32& pos) {
  const auto killed = tasks.create_event();
  const auto h = cont.emplace(create_t(), type.id(), killed, pos);
  auto& enemy = *cont.get(h);
  enemy.sprite = type.sprite();
  enemy.max_hp = enemy.hp;
  return make_entity_handle<EntityKind::Enemy>(h);
}

const EnemyType& Enemy::type() const {
  return EntityRegistry::get_enemy(_type);
}

} // namespace kawa
