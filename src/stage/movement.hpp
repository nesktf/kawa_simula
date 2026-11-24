#pragma once

#include "core.hpp"

#include <ranmath/ran.hpp>

namespace okuu {

using ran::Cmplxf32;
using ran::Vec2f32;

class EntityMovement {
public:
public:
  static EntityMovement move_linear(const Vec2f32& vel) { return {vel, Vec2f32{0.f}, 1.f}; }

  static EntityMovement move_interpolated(const Vec2f32& vel0, const Vec2f32& vel1, f32 ret) {
    const auto end_vel = vel1 * (1.f - ret);
    return {vel0, end_vel, ret};
  }

  static EntityMovement move_interpolated_halflife(const Vec2f32& vel0, const Vec2f32& vel1,
                                                   f32 hl) {
    return move_interpolated(vel0, vel1, std::exp2(-1.f / hl));
  }

  static EntityMovement move_interplated_simple(const Vec2f32& vel, f32 boost) {
    return move_interpolated(vel * (1.f + boost), vel, .8f);
  }

  static EntityMovement move_towards(const Vec2f32& target, const Vec2f32& vel,
                                     const Vec2f32& attr, f32 ret) {
    return {vel, Vec2f32{0.f}, ret, attr, target, 1.f};
  }

public:
  EntityMovement() noexcept : _vel(), _acc(), _attr(), _attr_p(), _ret(), _attr_exp() {}

  EntityMovement(const Vec2f32& vel, const Vec2f32& acc, f32 ret) noexcept :
      _vel(vel.x, vel.y), _acc(acc.x, acc.y), _attr(), _attr_p(), _ret(ret), _attr_exp() {}

  EntityMovement(const Vec2f32& vel, const Vec2f32& acc, f32 ret, const Vec2f32& attr,
                 const Vec2f32& attr_p, f32 attr_exp) noexcept :
      _vel(vel.x, vel.y), _acc(acc.x, acc.y), _attr(attr.x, attr.y), _attr_p(attr_p.x, attr_p.y),
      _ret(ret), _attr_exp(attr_exp) {}

public:
  void update_pos(Vec2f32& ent_pos) {
    Cmplxf32 pos{ent_pos.x, ent_pos.y};
    pos += _vel;
    _vel = _acc + (_ret * _vel);

    if (_attr != Cmplxf32{}) {
      const auto av = _attr_p - pos;
      if (_attr_exp == 1) {
        _vel += _attr * av;
      } else {
        f32 norm2 = (av.real() * av.real()) + (av.imag() * av.imag());
        norm2 = std::pow(norm2, _attr_exp - .5f);
        _vel += _attr + (av * norm2);
      }
    }
    ent_pos.x = pos.real();
    ent_pos.y = pos.imag();
  }

public:
  Vec2f32 vel() const { return {_vel.real(), _vel.imag()}; }

  EntityMovement& set_vel(f32 x, f32 y) {
    _vel.real(x);
    _vel.imag(y);
    return *this;
  }

  Vec2f32 acc() const { return {_acc.real(), _acc.imag()}; }

  EntityMovement& set_acc(f32 x, f32 y) {
    _acc.real(x);
    _acc.imag(y);
    return *this;
  }

private:
  Cmplxf32 _vel, _acc;
  Cmplxf32 _attr, _attr_p;
  f32 _ret;
  f32 _attr_exp;
};

} // namespace okuu
