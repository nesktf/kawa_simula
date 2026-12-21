#include "stage/laser_entity.hpp"

#include "util/logger.hpp"
#include <sol/sol.hpp>

namespace kawa {

Vec2f32 LaserRule::sample(f32 t) const {
  const auto visitor = [t]<typename T>(const T& rule) -> Vec2f32 {
    if constexpr (std::same_as<T, Linear>) {
      return rule.vel * t;
    } else if constexpr (std::same_as<T, Accel>) {
      return rule.vel * t + rule.acc * (0.5f * t * t);
    } else if constexpr (std::same_as<T, Sine>) {
      return rule.vel * t + rule.amplitude * ran::sin(rule.freq * t + rule.phase);
    } else if constexpr (std::same_as<T, SineExpanding>) {
      const f32 len = ran::length(rule.vel);
      Vec2f32 perp{0.f, 1.f};
      if (len > 0.0001f) {
        perp.x = -rule.vel.y / len;
        perp.y = rule.vel.x / len;
      }
      return rule.vel * t + perp * (rule.amplitude * t * ran::sin(rule.freq * t + rule.phase));
    } else if constexpr (std::same_as<T, Arc>) {
      const f32 angle = rule.turn_speed * t + rule.time_ofs;
      const f32 c = ran::cos(angle);
      const f32 s = ran::sin(angle);
      return {rule.radius.x * c - rule.radius.y * s, rule.radius.x * s + rule.radius.y * c};
    } else {
      static_assert(std::same_as<T, LuaFuncRef>);
      try {
        sol::protected_function_result result = rule.func()(t);
        if (!result.valid()) {
          const sol::error err = result;
          kawa_error("Laser rule callback failed: {}", err.what());
          return {};
        }
        if (result.get_type() == sol::type::table) {
          sol::table table = result;
          return {table.get_or("x", 0.f), table.get_or("y", 0.f)};
        }
        if (result.get_type() == sol::type::number) {
          const f32 value = result.get<f32>();
          return {value, 0.f};
        }
        return result.get<Vec2f32>();
      } catch (sol::error& err) {
        kawa_error("Laser rule callback failed: {}", err.what());
        return {};
      }
    }
  };
  return std::visit(visitor, _data);
}

LaserLine::LaserLine(create_t, EventHandle killed, EventHandle cleared, EventHandle activated,
                     const Vec2f32& a_, const Vec2f32& b_) :
    _killed(killed), _cleared(cleared), _activated(activated), a(a_), b(b_) {}

LaserLineHandle LaserLine::spawn(container_type& cont, TaskManager& tasks, const Vec2f32& a,
                                 const Vec2f32& b) {
  const auto killed = tasks.create_event();
  const auto cleared = tasks.create_event();
  const auto activated = tasks.create_event();
  const auto h = cont.emplace(create_t(), killed, cleared, activated, a, b);
  return make_entity_handle<EntityKind::LaserLine>(h);
}

CurvyLaser::CurvyLaser(create_t, EventHandle killed, EventHandle cleared, EventHandle activated,
                       const Vec2f32& pos_, u32 length) :
    _killed(killed), _cleared(cleared), _activated(activated), _trail(), pos(pos_),
    length_ticks(ran::max<u32>(length, 1)) {
  _trail.resize(length_ticks);
}

CurvyLaserHandle CurvyLaser::spawn(container_type& cont, TaskManager& tasks, const Vec2f32& pos,
                                   u32 length_ticks) {
  const auto killed = tasks.create_event();
  const auto cleared = tasks.create_event();
  const auto activated = tasks.create_event();
  const auto h = cont.emplace(create_t(), killed, cleared, activated, pos, length_ticks);
  cont.get(h)->push_trail();
  return make_entity_handle<EntityKind::CurvyLaser>(h);
}

void CurvyLaser::push_trail() {
  kawa_assert(!_trail.empty());
  if (_trail.empty()) {
    return;
  }
  const u32 capacity = static_cast<u32>(_trail.size());
  if (trail_count < capacity) {
    _trail[(trail_begin + trail_count) % capacity] = pos;
    ++trail_count;
  } else {
    _trail[trail_begin] = pos;
    trail_begin = (trail_begin + 1) % capacity;
  }
}

u32 CurvyLaser::sample_points(Vec<Vec2f32>& out) const {
  out.reserve(trail_count + 1);
  if (_trail.empty() || trail_count == 0) {
    out.push_back(pos);
    return 1;
  }

  const u32 capacity = static_cast<u32>(_trail.size());
  u32 count = 0;
  for (u32 i = 0; i < trail_count; ++i) {
    out.push_back(_trail[(trail_begin + i) % capacity]);
    ++count;
  }
  if (out.empty() || out.back() != pos) {
    out.push_back(pos);
    ++count;
  }
  return count;
}

ParametricLaser::ParametricLaser(create_t, EventHandle killed, EventHandle cleared,
                                 EventHandle activated, LaserRule&& rule, const Vec2f32& pos_) :
    _killed(killed), _cleared(cleared), _activated(activated), _rule(std::move(rule)), pos(pos_) {}

ParametricLaserHandle ParametricLaser::spawn(container_type& cont, TaskManager& tasks,
                                             LaserRule&& rule, const Vec2f32& pos) {
  const auto killed = tasks.create_event();
  const auto cleared = tasks.create_event();
  const auto activated = tasks.create_event();
  const auto h = cont.emplace(create_t(), killed, cleared, activated, std::move(rule), pos);
  return make_entity_handle<EntityKind::ParametricLaser>(h);
}

Vec2f32 ParametricLaser::point_at(f32 t) const {
  return pos + _rule.sample(t);
}

u32 ParametricLaser::sample_points(Vec<Vec2f32>& out) const {
  out.reserve(SAMPLE_COUNT + 1);
  const f32 start = timeshift + static_cast<f32>(age) * speed;
  const f32 span = std::max(timespan, 0.0001f);
  for (u32 i = 0; i <= SAMPLE_COUNT; ++i) {
    const f32 t = start + span * (static_cast<f32>(i) / static_cast<f32>(SAMPLE_COUNT));
    out.push_back(point_at(t));
  }
  return SAMPLE_COUNT;
}

} // namespace kawa
