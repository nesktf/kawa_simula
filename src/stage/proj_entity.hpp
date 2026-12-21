#pragma once

#include "render/renderer2d.hpp"
#include "stage/entities.hpp"

namespace kawa {

class Projectile {
private:
  struct create_t {};

public:
  enum ProjFlags : u16 {
    FLAG_NONE = 0,
    FLAG_MANUAL_ANGLE = 1 << 0,
    FLAG_NO_CLEAR = 1 << 1,
    FLAG_NO_GRAZE = 1 << 2,
    FLAG_NO_COLLISION = 1 << 3,
    FLAG_NO_AUTO_REMOVE = 1 << 4,
    FLAG_INDESTRUCTIBLE = 1 << 5,
    FLAG_NO_SPAWN_EFFECT = 1 << 6,
    FLAG_NO_CLEAR_EFFECT = 1 << 7,
    FLAG_NO_CLEAR_BONUS = 1 << 8,
  };

public:
  using container_type = Freelist<Projectile>;

public:
  static EnemyProjectileHandle spawn_enemy(container_type& cont, TaskManager& tasks,
                                           const Vec2f32& pos);
  static PlayerShotHandle spawn_player(container_type& cont, TaskManager& tasks,
                                       const Vec2f32& pos);

public:
  Projectile(create_t, EventHandle killed, EventHandle cleared, DrawLayer layer,
             const Vec2f32& pos);

public:
  Projectile& set_flag(ProjFlags flag, bool value = true) {
    if (value) {
      flags |= flag;
    } else {
      flags &= ~flag;
    }
    return *this;
  }

  bool uses_manual_angle() const noexcept { return flags & FLAG_MANUAL_ANGLE; }

  bool can_clear() const noexcept { return !(flags & FLAG_NO_CLEAR); }

  bool can_graze() const noexcept { return !(flags & FLAG_NO_GRAZE); }

  bool has_collision() const noexcept { return !(flags & FLAG_NO_COLLISION); }

  bool should_auto_remove() const noexcept { return !(flags & FLAG_NO_AUTO_REMOVE); }

  bool is_indestructible() const noexcept { return flags & FLAG_INDESTRUCTIBLE; }

  bool has_spawn_effect() const noexcept { return !(flags & FLAG_NO_SPAWN_EFFECT); }

  bool has_clear_effect() const noexcept { return !(flags & FLAG_NO_CLEAR_EFFECT); }

  bool has_clear_bonus() const noexcept { return !(flags & FLAG_NO_CLEAR_BONUS); }

public:
  EventHandle killed_event() const noexcept { return _killed; }

  EventHandle cleared_event() const noexcept { return _cleared; }

  DrawLayer layer() const noexcept { return _layer; }

  void set_layer(DrawLayer layer) noexcept { _layer = layer; }

  bool is_from_player() const noexcept { return _layer == DrawLayer::Player; }

private:
  EventHandle _killed;
  EventHandle _cleared;
  DrawLayer _layer;

public:
  MovementState movement{};
  Vec2f32 pos{};
  Vec2f32 scale{1.f, 1.f};
  u64 age = 0;
  f32 rot = 0.f;
  f32 ang_speed = 0.f;
  u32 color = 0xFFFFFFFFu;
  SpriteOrAnim sprite{};
  AnimState anim{};
  Hitbox hitbox{};
  Hitbox graze{};
  f32 damage = 0.f;
  f32 offscreen_margin = 32.f;
  u32 spawn_delay = 0;
  u32 timeout = 0;
  BlendMode blend = BlendMode::Alpha;
  u16 flags = FLAG_NONE;
  bool grazed = false;
  bool dead = false;
};

} // namespace kawa
