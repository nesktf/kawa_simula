#pragma once

#include "stage/freelist.hpp"
#include "stage/movement.hpp"

#include <sol/sol.hpp>

namespace okuu {

using EntityHandle = FreelistHandle;

class Entity {
private:
  struct create_t {};

public:
  static EntityHandle spawn_entity(Freelist<Entity>& ents);

public:
  Entity(create_t, u32 birth);

public:
  void update();
  ran::Mat4f32 transform() const;

public:
  u32 _birth, _ticks;

public:
  sol::optional<sol::coroutine> state_handler;
  EntityMovement movement;
  Vec2f32 pos;
  Vec2f32 scale;
  f32 rot;
  f32 ang_speed;
  u32 flags;
};

} // namespace okuu
