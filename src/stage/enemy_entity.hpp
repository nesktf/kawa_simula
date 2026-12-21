#pragma once

#include "stage/entities.hpp"

namespace kawa {

class Enemy {
private:
  struct create_t {};

public:
  using container_type = Freelist<Enemy>;
  using handle_type = EnemyHandle;

public:
  static EnemyHandle spawn(container_type& cont, TaskManager& tasks, const EnemyType& type,
                           const Vec2f32& pos);

public:
  Enemy(create_t, EnemyId type, EventHandle killed, const Vec2f32& pos);

public:
  const EnemyType& type() const;

  EventHandle killed_event() const noexcept { return _killed; }

private:
  EnemyId _type;
  EventHandle _killed;

public:
  Vec2f32 pos{};
  MovementState movement{};
  SpriteOrAnim sprite{};
  AnimState anim{};
  f32 hp = 10.f;
  f32 max_hp = 1.f;
  f32 shot_hitbox = 8.f;
  f32 hurt_hitbox = 8.f;
  u64 age = 0;
  bool dead = false;
};

} // namespace kawa
