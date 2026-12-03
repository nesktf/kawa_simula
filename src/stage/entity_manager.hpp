#pragma once

#include "entity/player.hpp"
#include "util/freelist.hpp"

#include <ranmath/ran.hpp>
#include <sol/sol.hpp>

#include <queue>
#include <variant>

namespace kawa {

using ran::Cmplxf32;
using ran::Vec2f32;

class EntityManager;
using EntityHandle = FreelistHandle;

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

class PlayerEntity {
public:
  PlayerEntity(PlayerId id) noexcept : _id(id) {}

public:
  PlayerId id() const noexcept { return _id; }

private:
  PlayerId _id;

public:
  Vec2f32 pos{};
  Vec2f32 scale{};
  f32 rot{};
  u32 health{};
  u32 points{};
  u32 graze{};
  sol::optional<sol::table> userdata{};
};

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
