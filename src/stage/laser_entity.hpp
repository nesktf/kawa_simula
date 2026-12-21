#pragma once

#include "render/renderer2d.hpp"
#include "script/context.hpp"
#include "stage/entities.hpp"

#include <variant>

namespace kawa {

template<typename Derived>
class LaserFlags {
public:
  enum Flags : u16 {
    FLAG_NONE = 0,
    FLAG_NO_CLEAR = 1 << 0,
    FLAG_NO_GRAZE = 1 << 1,
    FLAG_NO_COLLISION = 1 << 2,
    FLAG_NO_CLEAR_BONUS = 1 << 3,
    FLAG_COLLISION_ACTIVE = 1 << 4,
    FLAG_ACTIVATED = 1 << 5,
    FLAG_GRAZED = 1 << 6,
  };

public:
  Derived& set_flag(Flags flag, bool value = true) noexcept {
    if (value) {
      flags |= flag;
    } else {
      flags &= ~flag;
    }
    return static_cast<Derived&>(*this);
  }

public:
  bool can_clear() const noexcept { return !(flags & FLAG_NO_CLEAR); }

  bool can_graze() const noexcept { return !(flags & FLAG_NO_GRAZE); }

  bool has_collision() const noexcept { return !(flags & FLAG_NO_COLLISION); }

  bool has_clear_bonus() const noexcept { return !(flags & FLAG_NO_CLEAR_BONUS); }

  bool is_collision_active() const noexcept { return (flags & FLAG_COLLISION_ACTIVE); }

  bool is_activated() const noexcept { return (flags & FLAG_ACTIVATED); }

  bool is_grazed() const noexcept { return (flags & FLAG_GRAZED); }

public:
  u16 flags = FLAG_NONE;
};

class LaserLine : public LaserFlags<LaserLine> {
private:
  struct create_t {};

public:
  using container_type = Freelist<LaserLine>;

public:
  static LaserLineHandle spawn(container_type& cont, TaskManager& tasks, const Vec2f32& a,
                               const Vec2f32& b);

  static void update(container_type& cont, TaskManager& tasks);

public:
  LaserLine(create_t, EventHandle killed, EventHandle cleared, EventHandle activated,
            const Vec2f32& a, const Vec2f32& b);

public:
  EventHandle killed_event() const noexcept { return _killed; }

  EventHandle cleared_event() const noexcept { return _cleared; }

  EventHandle activated_event() const noexcept { return _activated; }

private:
  EventHandle _killed;
  EventHandle _cleared;
  EventHandle _activated;

public:
  Vec2f32 a{};
  Vec2f32 b{};
  BlendMode blend = BlendMode::Add;
  f32 width = 1.f;
  f32 width_exponent = 1.f;
  u32 color = 0xFFFFFFFFu;
  u32 charge_ticks = 0;
  u32 duration_ticks = 1;
  u32 age = 0;
  bool dead = false;
};

class CurvyLaser : public LaserFlags<CurvyLaser> {
private:
  struct create_t {};

public:
  using container_type = Freelist<CurvyLaser>;
  static constexpr size_t TRAIL_SMALL_SIZE = 16;

public:
  static CurvyLaserHandle spawn(container_type& cont, TaskManager& tasks, const Vec2f32& pos,
                                u32 length_ticks);

public:
  CurvyLaser(create_t, EventHandle killed, EventHandle cleared, EventHandle activated,
             const Vec2f32& pos, u32 length_ticks);

public:
  void push_trail();
  u32 sample_points(Vec<Vec2f32>& out) const;

public:
  EventHandle killed_event() const noexcept { return _killed; }

  EventHandle cleared_event() const noexcept { return _cleared; }

  EventHandle activated_event() const noexcept { return _activated; }

private:
  EventHandle _killed;
  EventHandle _cleared;
  EventHandle _activated;
  SmallVec<Vec2f32, TRAIL_SMALL_SIZE> _trail;

public:
  Vec2f32 pos{};
  MovementState movement{};
  BlendMode blend = BlendMode::Add;
  f32 width = 1.f;
  f32 width_exponent = 1.f;
  u32 color = 0xFFFFFFFFu;
  u32 length_ticks = 1;
  u32 duration_ticks = 1;
  u32 age = 0;
  u32 trail_begin = 0;
  u32 trail_count = 0;
  bool dead = false;
};

class LaserRule {
private:
  struct create_t {};

public:
  struct Linear {
    Vec2f32 vel{};
  };

  struct Accel {
    Vec2f32 vel;
    Vec2f32 acc;
  };

  struct Sine {
    Vec2f32 vel;
    Vec2f32 amplitude;
    f32 freq;
    f32 phase;
  };

  struct SineExpanding {
    Vec2f32 vel;
    f32 amplitude;
    f32 freq;
    f32 phase;
  };

  struct Arc {
    Vec2f32 radius;
    f32 turn_speed;
    f32 time_ofs;
  };

  using RuleData = std::variant<Linear, Accel, Sine, SineExpanding, Arc, LuaFuncRef>;

public:
  static LaserRule from_func(const sol::protected_function& func) {
    return {create_t(), std::in_place_type<LuaFuncRef>, func};
  }

  static LaserRule make_linear(const Vec2f32& vel) {
    return {create_t(), std::in_place_type<Linear>, vel};
  }

  static LaserRule make_accel(const Vec2f32& vel, const Vec2f32& acc) {
    return {create_t(), std::in_place_type<Accel>, vel, acc};
  }

  static LaserRule make_sine(const Vec2f32& vel, const Vec2f32& ampl, f32 freq, f32 phase) {
    return {create_t(), std::in_place_type<Sine>, vel, ampl, freq, phase};
  }

  static LaserRule make_sine_exp(const Vec2f32& vel, f32 ampl, f32 freq, f32 phase) {
    return {create_t(), std::in_place_type<SineExpanding>, vel, ampl, freq, phase};
  }

  static LaserRule make_arc(const Vec2f32& radius, f32 turn_speed, f32 time_ofs) {
    return {create_t(), std::in_place_type<Arc>, radius, turn_speed, time_ofs};
  }

public:
  template<typename T, typename... Args>
  LaserRule(create_t, std::in_place_type_t<T> tag, Args&&... args) :
      _data(tag, std::forward<Args>(args)...) {}

public:
  Vec2f32 sample(f32 t) const;

private:
  RuleData _data;
};

class ParametricLaser : public LaserFlags<ParametricLaser> {
private:
  struct create_t {};

public:
  static constexpr u32 SAMPLE_COUNT = 32;

public:
  using container_type = Freelist<ParametricLaser>;

public:
  static ParametricLaserHandle spawn(container_type& cont, TaskManager& tasks, LaserRule&& rule,
                                     const Vec2f32& pos);

public:
  ParametricLaser(create_t, EventHandle killed, EventHandle cleared, EventHandle activated,
                  LaserRule&& rule, const Vec2f32& pos);

public:
  Vec2f32 point_at(f32 t) const;

  u32 sample_points(Vec<Vec2f32>& out) const;

public:
  EventHandle killed_event() const noexcept { return _killed; }

  EventHandle cleared_event() const noexcept { return _cleared; }

  EventHandle activated_event() const noexcept { return _activated; }

  const LaserRule& rule() const noexcept { return _rule; }

private:
  EventHandle _killed;
  EventHandle _cleared;
  EventHandle _activated;
  LaserRule _rule;

public:
  Vec2f32 pos{};
  BlendMode blend = BlendMode::Add;
  f32 timespan = 1.f;
  f32 speed = 1.f;
  f32 timeshift = 0.f;
  f32 width = 1.f;
  f32 width_exponent = 1.f;
  u32 color = 0xFFFFFFFFu;
  u32 duration_ticks = 1;
  u32 age = 0;
  bool dead = false;
};

} // namespace kawa
