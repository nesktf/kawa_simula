#pragma once

#include "stage/entities.hpp"

namespace kawa {

class Item {
private:
  struct create_t {};

public:
  using container_type = Freelist<Item>;

public:
  static ItemHandle spawn(container_type& cont, TaskManager& tasks, const ItemType& type,
                          const Vec2f32& pos);

public:
  Item(create_t, ItemId type, EventHandle collected, EventHandle killed, const Vec2f32& pos);

public:
  const ItemType& type() const;

  EventHandle collected_event() const noexcept { return _collected; }

  EventHandle killed_event() const noexcept { return _killed; }

public:
  ItemId _type;
  EventHandle _collected;
  EventHandle _killed;

public:
  Vec2f32 pos{};
  Vec2f32 scale{1.f, 1.f};
  u32 color = 0xFFFFFFFFu;
  MovementState movement{};
  SpriteOrAnim sprite{};
  AnimState anim{};
  f32 hitbox = 1.f;
  f32 magnet_speed = 8.f;
  u64 age = 0;
  bool auto_collect = true;
  bool magnet = false;
  bool dead = false;
};

} // namespace kawa
