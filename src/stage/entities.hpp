#pragma once

#include "model/player_type.hpp"
#include "render/renderer2d.hpp"
#include "stage/entity_movement.hpp"
#include "stage/task_manager.hpp"
#include "util/freelist.hpp"

#define KAWA_DEFINE_ENTITY_HANDLE(_typename) \
  using _typename##Handle = TypedHandle<EntityKind::_typename>

namespace kawa {

class EnemyType;
class ItemType;
class EntityHandle;

class PlayerType;
class ShotType;

enum class EntityKind : u8 {
  Enemy = 0,
  EnemyProjectile,
  PlayerShot,
  Item,
  VisualSprite,
  VisualText,
  LaserLine,
  CurvyLaser,
  ParametricLaser,
};

template<EntityKind Tag>
class TypedHandle {
public:
  struct create_t {};

public:
  TypedHandle(create_t, FreelistHandle handle) noexcept : _handle(handle) {
    kawa_assert(handle != FREELIST_HANDLE_NONE);
  }

public:
  constexpr FreelistHandle value() const noexcept { return _handle; }

public:
  constexpr bool operator==(const TypedHandle&) const noexcept = default;
  auto operator<=>(const TypedHandle&) const noexcept = default;

private:
  FreelistHandle _handle;
};

template<EntityKind Tag>
TypedHandle<Tag> make_entity_handle(FreelistHandle h) {
  kawa_assert(h != FREELIST_HANDLE_NONE);
  return {typename TypedHandle<Tag>::create_t{}, h};
}

KAWA_DEFINE_ENTITY_HANDLE(Enemy);
KAWA_DEFINE_ENTITY_HANDLE(EnemyProjectile);
KAWA_DEFINE_ENTITY_HANDLE(PlayerShot);
KAWA_DEFINE_ENTITY_HANDLE(Item);
KAWA_DEFINE_ENTITY_HANDLE(VisualSprite);
KAWA_DEFINE_ENTITY_HANDLE(VisualText);
KAWA_DEFINE_ENTITY_HANDLE(LaserLine);
KAWA_DEFINE_ENTITY_HANDLE(CurvyLaser);
KAWA_DEFINE_ENTITY_HANDLE(ParametricLaser);

class EntityHandle {
public:
  template<EntityKind Tag>
  constexpr EntityHandle(TypedHandle<Tag> handle) noexcept : _tag(Tag), _value(handle.value()) {}

public:
  template<EntityKind Tag>
  constexpr Optional<TypedHandle<Tag>> to_typed() const noexcept {
    return _tag == Tag
           ? Optional<TypedHandle<Tag>>{in_place, typename TypedHandle<Tag>::create_t(), _value}
           : Optional<TypedHandle<Tag>>{};
  }

public:
  EntityKind kind() const noexcept { return _tag; }

  FreelistHandle value() const noexcept { return _value; }

public:
  bool operator==(const EntityHandle&) const noexcept = default;
  auto operator<=>(const EntityHandle&) const noexcept = default;

private:
  EntityKind _tag;
  FreelistHandle _value;
};

struct AnimState {
  u16 frame = 0;
  u32 tick = 0;

  void reset() noexcept {
    frame = 0;
    tick = 0;
  }

  void advance(SpriteOrAnim sprite, u32 ticks = 1);
  SpriteId current_sprite(SpriteOrAnim sprite) const;
};

struct Hitbox {
  static bool point_in_hitbox(const Vec2f32& center, const Vec2f32& point, const Vec2f32& radius);

  bool contains(const Vec2f32& center, const Vec2f32& point) const;

  bool is_degenerate() const noexcept { return radius.x <= 0.f || radius.y <= 0.f; }

  Vec2f32 radius{0.f, 0.f};
};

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

class VisualSprite {
private:
  struct create_t {};

public:
  using container_type = Freelist<VisualSprite>;

public:
  static VisualSpriteHandle spawn(container_type& cont, TaskManager& tasks, const Vec2f32& pos);

public:
  VisualSprite(create_t, EventHandle killed, const Vec2f32& pos);

public:
  EventHandle killed_event() const noexcept { return _killed; }

private:
  EventHandle _killed;

public:
  Vec2f32 pos{};
  Vec2f32 scale{1.f, 1.f};
  f32 rot = 0.f;
  f32 ang_speed = 0.f;
  u32 color = 0xFFFFFFFFu;
  u32 color_end = 0xFFFFFFFFu;
  f32 alpha = 1.f;
  f32 alpha_end = 0.f;
  SpriteOrAnim sprite{};
  AnimState anim{};
  MovementState movement{};
  DrawLayer layer = DrawLayer::Particle;
  BlendMode blend = BlendMode::Add;
  u32 timeout = 1;
  u64 age = 0;
  bool required = false;
  bool visible = true;
  bool dead = false;
};

class VisualText {
private:
  struct create_t {};

public:
  using container_type = Freelist<VisualText>;

public:
  static VisualTextHandle spawn(container_type& cont, TaskManager& tasks, const Vec2f32& pos);

public:
  VisualText(create_t, EventHandle killed, const Vec2f32& pos);

public:
  EventHandle killed_event() const noexcept { return _killed; }

private:
  EventHandle _killed;

public:
  std::string text{};
  FontId font = FONT_ID_DEFAULT;
  Vec2f32 pos{};
  Vec2f32 scale{1.f, 1.f};
  f32 rot = 0.f;
  u16 size = 0;
  TextAlign align = TextAlign::Left;
  u32 color = 0xFFFFFFFFu;
  u32 outline_color = 0x000000FFu;
  u8 outline_size = 0;
  f32 alpha = 1.f;
  DrawLayer layer = DrawLayer::Ui;
  u32 timeout = 0;
  u64 age = 0;
  bool visible = true;
  bool dead = false;
};

class PlayerState {
public:
  struct PlayerEvents {
    EventHandle shoot;
    EventHandle bomb_used;
    EventHandle hit;
    EventHandle death;
    EventHandle respawn;
    EventHandle focus_changed;
    EventHandle power_changed;
    EventHandle graze;
    EventHandle item_collected;
  };

public:
  static PlayerState create(TaskManager& tasks);

public:
  PlayerState();

public:
  void init(TaskManager& tasks, const PlayerType& type, PlayerShotId shot, const Vec2f32& pos);
  void reset();

public:
  const PlayerType& type() const;
  const PlayerType::ShotType& shot() const;
  const PlayerEvents& events() const;

private:
  NullPlayerId _type;
  NullPlayerShotId _shot;
  Optional<PlayerEvents> _events;

public:
  PlayerStats stats{};
  NullTaskHandle shot_task{};
  NullTaskHandle bomb_task{};
  NullTaskHandle controller_task{};
  Vec2f32 pos{};
  Vec2f32 vel{};
  f32 focus_delta = 0.f;
  bool is_focused = false;
  bool is_shooting = false;
  bool is_bombing = false;
  bool alive = true;
  u32 lives = 3;
  u32 bombs = 3;
  f32 power = 0.f;
  u64 score = 0;
  u64 graze = 0;
  u32 invuln_ticks = 0;
  u32 deathbomb_ticks = 0;
  u32 deathbomb_window = 8;
  u32 bomb_duration = 180;
};

} // namespace kawa

#undef KAWA_DEFINE_ENTITY_HANDLE
