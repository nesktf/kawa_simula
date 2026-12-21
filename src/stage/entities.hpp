#pragma once

#include "stage/task_manager.hpp"
#include "util/freelist.hpp"

#define KAWA_DEFINE_ENTITY_HANDLE(_typename, _kind_tag)         \
  class _typename;                                              \
  using _kind_tag##Handle = TypedHandle<EntityKind::_kind_tag>; \
  template<>                                                    \
  struct EntityMapper<EntityKind::_kind_tag> {                  \
    using type = _typename;                                     \
  }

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

template<EntityKind Tag>
struct EntityMapper;

template<EntityKind Tag>
using EntityMapper_t = typename EntityMapper<Tag>::type;

KAWA_DEFINE_ENTITY_HANDLE(Enemy, Enemy);
KAWA_DEFINE_ENTITY_HANDLE(Projectile, EnemyProjectile);
KAWA_DEFINE_ENTITY_HANDLE(Projectile, PlayerShot);
KAWA_DEFINE_ENTITY_HANDLE(Item, Item);
KAWA_DEFINE_ENTITY_HANDLE(VisualSprite, VisualSprite);
KAWA_DEFINE_ENTITY_HANDLE(VisualText, VisualText);
KAWA_DEFINE_ENTITY_HANDLE(LaserLine, LaserLine);
KAWA_DEFINE_ENTITY_HANDLE(CurvyLaser, CurvyLaser);
KAWA_DEFINE_ENTITY_HANDLE(ParametricLaser, ParametricLaser);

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

class MovementState {
public:
  static constexpr MovementState linear(const Vec2f32& vel) noexcept {
    return {vel, Vec2f32{0.f}, Cmplxf32{1.f}};
  }

  static constexpr MovementState accel(const Vec2f32& vel, const Vec2f32& acc) noexcept {
    return {vel, acc, Cmplxf32{1.f}};
  }

  static constexpr MovementState dampen(const Vec2f32& vel, const Cmplxf32& ret) noexcept {
    return {vel, Vec2f32{0.f}, ret};
  }

  static constexpr MovementState lerp(const Vec2f32& vel0, const Vec2f32& vel1,
                                      const Cmplxf32& ret) noexcept {
    const Cmplxf32 v0{vel0.x, vel0.y};
    const Cmplxf32 v1{vel1.x, vel1.y};
    const auto end_vel = v1 * (Cmplxf32{1.f} - ret);
    return {v0, end_vel, ret};
  }

  static constexpr MovementState lerp_hl(const Vec2f32& vel0, const Vec2f32& vel1,
                                         f32 hl) noexcept {
    return lerp(vel0, vel1, Cmplxf32{std::exp2(-1.f / hl)});
  }

  static constexpr MovementState lerp_boost(const Vec2f32& vel, f32 boost) noexcept {
    return lerp(vel * (1.f + boost), vel, Cmplxf32{.8f});
  }

  static constexpr MovementState to_target(const Vec2f32& target, const Vec2f32& vel,
                                           const Cmplxf32& attr,
                                           const Cmplxf32& ret = Cmplxf32{0.f},
                                           f32 attr_exp = 1.f) noexcept {
    return {vel, Vec2f32{0.f}, ret, attr, target, attr_exp};
  }

  static constexpr MovementState from_to(const Vec2f32& origin, const Vec2f32& target,
                                         const Cmplxf32& attr, const Cmplxf32& ret = Cmplxf32{0.f},
                                         f32 attr_exp = 1.f) {
    auto state = to_target(target, Vec2f32{0.f}, attr, ret, attr_exp);
    Vec2f32 pos = origin;
    state.update_pos(pos);
    return state;
  }

public:
  constexpr MovementState() noexcept : vel(), acc(), ret(1.f), attr(), attr_p(), attr_exp(1.f) {}

  constexpr MovementState(const Cmplxf32& vel_, const Cmplxf32& acc_,
                          const Cmplxf32& ret_) noexcept :
      vel(vel_), acc(acc_), ret(ret_), attr(), attr_p(), attr_exp(1.f) {}

  constexpr MovementState(const Vec2f32& vel_, const Vec2f32& acc_, const Cmplxf32& ret_) noexcept
      : vel(vel_.x, vel_.y), acc(acc_.x, acc_.y), ret(ret_), attr(), attr_p(), attr_exp(1.f) {}

  constexpr MovementState(const Cmplxf32& vel_, const Cmplxf32& acc_, const Cmplxf32& ret_,
                          const Cmplxf32& attr_, const Cmplxf32& attr_p_,
                          f32 attr_exp_ = 1.f) noexcept :
      vel(vel_), acc(acc_), ret(ret_), attr(attr_), attr_p(attr_p_), attr_exp(attr_exp_) {}

  constexpr MovementState(const Vec2f32& vel_, const Vec2f32& acc_, const Cmplxf32& ret_,
                          const Cmplxf32& attr_, const Vec2f32& attr_p_,
                          f32 attr_exp_ = 1.f) noexcept :
      vel(vel_.x, vel_.y), acc(acc_.x, acc_.y), ret(ret_), attr(attr_),
      attr_p(attr_p_.x, attr_p_.y), attr_exp(attr_exp_) {}

public:
  constexpr void update_pos(Vec2f32& ent_pos) {
    Cmplxf32 pos{ent_pos.x, ent_pos.y};
    pos += vel;
    vel = acc + (ret * vel);

    if (attr != Cmplxf32{}) {
      const auto av = attr_p - pos;
      if (attr_exp == 1.f) {
        vel += attr * av;
      } else if (av != Cmplxf32{}) {
        const f32 norm2 = (av.real() * av.real()) + (av.imag() * av.imag());
        const f32 factor = std::pow(norm2, 0.5f * attr_exp - 0.5f);
        vel += attr * (av * factor);
      }
    }
    ent_pos.x = pos.real();
    ent_pos.y = pos.imag();
  }

public:
  constexpr Vec2f32 vel_vec() const noexcept { return {vel.real(), vel.imag()}; }

  constexpr Vec2f32 acc_vec() const noexcept { return {acc.real(), acc.imag()}; }

  constexpr MovementState& set_vel(f32 x, f32 y) noexcept {
    vel.real(x);
    vel.imag(y);
    return *this;
  }

  constexpr MovementState& set_acc(f32 x, f32 y) noexcept {
    acc.real(x);
    acc.imag(y);
    return *this;
  }

  constexpr MovementState& set_ret(const Cmplxf32& ret_) noexcept {
    ret = ret_;
    return *this;
  }

  constexpr MovementState& set_attr(const Vec2f32& target, const Cmplxf32& attr_,
                                    f32 exp_ = 1.f) noexcept {
    attr_p.real(target.x);
    attr_p.imag(target.y);
    attr = attr_;
    attr_exp = exp_;
    return *this;
  }

public:
  Cmplxf32 vel, acc;
  Cmplxf32 ret;
  Cmplxf32 attr, attr_p;
  f32 attr_exp;
};

} // namespace kawa

#undef KAWA_DEFINE_ENTITY_HANDLE
