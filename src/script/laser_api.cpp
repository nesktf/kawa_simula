#include "script/laser_api.hpp"

#include "script/stage_api.hpp"
#include "script/task_api.hpp"

#include <fmt/format.h>

namespace kawa {

namespace {

template<typename T>
void apply_laser_flags(T& laser, sol::optional<sol::table> flags) {
  if (!flags) {
    return;
  }
  const auto set = [&](std::string_view name, typename T::Flags flag) {
    laser.set_flag(flag, flags->get_or(name, false));
  };
  set("no_clear", T::FLAG_NO_CLEAR);
  set("no_graze", T::FLAG_NO_GRAZE);
  set("no_collision", T::FLAG_NO_COLLISION);
  set("no_clear_bonus", T::FLAG_NO_CLEAR_BONUS);
}

BlendMode parse_laser_blend(sol::table args) {
  const auto blend = args.get<sol::optional<std::string_view>>("blend");
  if (!blend) {
    return BlendMode::Add;
  }
  return LuaContext::parse_blend(*blend);
}

void bind_laser_task(LuaContext& ctx, sol::table args, EntityHandle handle, sol::object wrapper) {
  const auto task = args.get<sol::optional<sol::protected_function>>("task");
  if (!task) {
    return;
  }
  sol::variadic_results task_args;
  task_args.push_back(wrapper);
  const auto task_handle = ctx.tasks().spawn_immediate(*task, task_args);
  ctx.tasks().bind_entity(task_handle, handle);
}

} // namespace

LuaLaserLine::LuaLaserLine(Stage& stage, LaserLineHandle handle) noexcept :
    LuaEntity(stage, EntityHandle{handle}) {}

LaserLine& LuaLaserLine::_get() const {
  auto* laser = _stage->entity_at(*_handle.to_typed<EntityKind::LaserLine>());
  if (!laser) {
    throw sol::error("LaserLine is not alive");
  }
  return *laser;
}

Vec2f32& LuaLaserLine::pos() const {
  return _get().a;
}

void LuaLaserLine::set_pos(const Vec2f32& value) const {
  _get().a = value;
}

f32 LuaLaserLine::width() const {
  return _get().width;
}

void LuaLaserLine::set_width(f32 value) const {
  _get().width = value;
}

u32 LuaLaserLine::color() const {
  return _get().color;
}

void LuaLaserLine::set_color(u32 value) const {
  _get().color = value;
}

bool LuaLaserLine::collision_active() const {
  return _get().is_collision_active();
}

u64 LuaLaserLine::age() const {
  return _get().age;
}

void LuaLaserLine::set_endpoints(const Vec2f32& a, const Vec2f32& b) const {
  auto& laser = _get();
  laser.a = a;
  laser.b = b;
}

void LuaLaserLine::set_pos_angle(const Vec2f32& pos, f32 angle, sol::optional<f64> length) const {
  auto& laser = _get();
  f32 len = static_cast<f32>(length.value_or(ran::length(laser.b - laser.a)));
  if (len < 0.f) {
    len = 0.f;
  }
  laser.a = pos;
  laser.b = pos + Vec2f32{ran::cos(angle) * len, ran::sin(angle) * len};
}

void LuaLaserLine::clear(sol::optional<bool> to_items) const {
  _stage->clear_laser_line(*_handle.to_typed<EntityKind::LaserLine>(), to_items.value_or(true));
}

void LuaLaserLine::kill() const {
  _stage->kill_entity(*_handle.to_typed<EntityKind::LaserLine>());
}

sol::table LuaLaserLine::events() const {
  const auto& laser = _get();
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  out["killed"] = LuaEvent{laser.killed_event(), _stage->tasks()};
  out["cleared"] = LuaEvent{laser.cleared_event(), _stage->tasks()};
  out["activated"] = LuaEvent{laser.activated_event(), _stage->tasks()};
  return out;
}

LuaCurvyLaser::LuaCurvyLaser(Stage& stage, CurvyLaserHandle handle) noexcept :
    LuaEntity(stage, EntityHandle{handle}) {}

CurvyLaser& LuaCurvyLaser::_get() const {
  auto* laser = _stage->entity_at(*_handle.to_typed<EntityKind::CurvyLaser>());
  if (!laser) {
    throw sol::error("CurvyLaser is not alive");
  }
  return *laser;
}

Vec2f32& LuaCurvyLaser::pos() const {
  return _get().pos;
}

void LuaCurvyLaser::set_pos(const Vec2f32& value) const {
  _get().pos = value;
}

f32 LuaCurvyLaser::width() const {
  return _get().width;
}

void LuaCurvyLaser::set_width(f32 value) const {
  _get().width = value;
}

u32 LuaCurvyLaser::color() const {
  return _get().color;
}

void LuaCurvyLaser::set_color(u32 value) const {
  _get().color = value;
}

bool LuaCurvyLaser::collision_active() const {
  return _get().is_collision_active();
}

u64 LuaCurvyLaser::age() const {
  return _get().age;
}

void LuaCurvyLaser::set_movement(const MovementState& movement) const {
  _get().movement = movement;
}

void LuaCurvyLaser::clear(sol::optional<bool> to_items) const {
  _stage->clear_curvy_laser(*_handle.to_typed<EntityKind::CurvyLaser>(), to_items.value_or(true));
}

void LuaCurvyLaser::kill() const {
  _stage->kill_entity(*_handle.to_typed<EntityKind::CurvyLaser>());
}

sol::table LuaCurvyLaser::events() const {
  const auto& laser = _get();
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  out["killed"] = LuaEvent{laser.killed_event(), _stage->tasks()};
  out["cleared"] = LuaEvent{laser.cleared_event(), _stage->tasks()};
  out["activated"] = LuaEvent{laser.activated_event(), _stage->tasks()};
  return out;
}

LuaParametricLaser::LuaParametricLaser(Stage& stage, ParametricLaserHandle handle) noexcept :
    LuaEntity(stage, EntityHandle{handle}) {}

ParametricLaser& LuaParametricLaser::_get() const {
  auto* laser = _stage->entity_at(*_handle.to_typed<EntityKind::ParametricLaser>());
  if (!laser) {
    throw sol::error("ParametricLaser is not alive");
  }
  return *laser;
}

Vec2f32& LuaParametricLaser::pos() const {
  return _get().pos;
}

void LuaParametricLaser::set_pos(const Vec2f32& value) const {
  _get().pos = value;
}

f32 LuaParametricLaser::width() const {
  return _get().width;
}

void LuaParametricLaser::set_width(f32 value) const {
  _get().width = value;
}

u32 LuaParametricLaser::color() const {
  return _get().color;
}

void LuaParametricLaser::set_color(u32 value) const {
  _get().color = value;
}

bool LuaParametricLaser::collision_active() const {
  return _get().is_collision_active();
}

u64 LuaParametricLaser::age() const {
  return _get().age;
}

Vec2f32 LuaParametricLaser::pos_at(f32 t) const {
  return _get().point_at(t);
}

void LuaParametricLaser::clear(sol::optional<bool> to_items) const {
  _stage->clear_parametric_laser(*_handle.to_typed<EntityKind::ParametricLaser>(),
                                 to_items.value_or(true));
}

void LuaParametricLaser::kill() const {
  _stage->kill_entity(*_handle.to_typed<EntityKind::ParametricLaser>());
}

sol::table LuaParametricLaser::events() const {
  const auto& laser = _get();
  sol::state_view lua = _stage->tasks().lua();
  sol::table out = lua.create_table();
  out["killed"] = LuaEvent{laser.killed_event(), _stage->tasks()};
  out["cleared"] = LuaEvent{laser.cleared_event(), _stage->tasks()};
  out["activated"] = LuaEvent{laser.activated_event(), _stage->tasks()};
  return out;
}

LuaLaserLine LuaStage::spawn_laser_line(sol::table args) const {
  auto* ctx = LuaContext::ref_from_lua(sol::state_view(args.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  const auto a = LuaContext::parse_vec2(args["pos"]);
  if (!a) {
    throw sol::error("LaserLine requires starting position");
  }
  const auto b = LuaContext::parse_vec2(args["target"]);
  if (!b) {
    throw sol::error("LaserLine requires target position");
  }
  const f32 width = args.get_or("width", 1.f);
  const i64 charge = args.get_or("charge_ticks", 0);
  const i64 duration = args.get_or("duration_ticks", 0);
  if (width <= 0.f) {
    throw sol::error("LaserLine width must be positive");
  }
  if (charge < 0 || duration <= 0 || charge >= duration) {
    throw sol::error("LaserLine requires 0 <= charge_ticks < duration_ticks");
  }

  const auto handle = _stage->spawn_laser_line(*a, *b);
  auto* laser = _stage->entity_at(handle);
  kawa_assert(laser);
  laser->width = width;
  laser->charge_ticks = static_cast<u32>(charge);
  laser->duration_ticks = static_cast<u32>(duration);
  laser->color = args.get_or("color", 0xFFFFFFFFu);
  laser->width_exponent = args.get_or("width_exponent", 1.f);
  laser->blend = parse_laser_blend(args);
  apply_laser_flags(*laser, args.get<sol::optional<sol::table>>("flags"));

  const LuaLaserLine wrapper{*_stage, handle};
  bind_laser_task(*ctx, args, EntityHandle{handle}, sol::make_object(ctx->lua(), wrapper));
  return wrapper;
}

LuaCurvyLaser LuaStage::spawn_laser_curvy(sol::table args) const {
  auto* ctx = LuaContext::ref_from_lua(sol::state_view(args.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  const auto pos = LuaContext::parse_vec2(args["pos"]);
  if (!pos) {
    throw sol::error("CurvyLaser requires a starting position");
  }
  if (args.get_type() == sol::type::none || !args["movement"].is<MovementState>()) {
    throw sol::error("CurvyLaser requires a valid 'movement' MoveParams");
  }
  const i64 length = args.get_or("length_ticks", 0);
  const i64 duration = args.get_or("duration_ticks", 0);
  const f32 width = args.get_or("width", 1.f);
  if (width <= 0.f) {
    throw sol::error("CurvyLaser width must be positive");
  }
  if (length <= 0 || duration <= 0) {
    throw sol::error("CurvyLaser requires positive length_ticks and duration_ticks");
  }

  const auto handle = _stage->spawn_curvy_laser(*pos, static_cast<u32>(length));
  auto* laser = _stage->entity_at(handle);
  kawa_assert(laser);
  laser->movement = args["movement"].get<MovementState>();
  laser->width = width;
  laser->duration_ticks = static_cast<u32>(duration);
  laser->color = args.get_or("color", 0xFFFFFFFFu);
  laser->width_exponent = args.get_or("width_exponent", 1.f);
  laser->blend = parse_laser_blend(args);
  apply_laser_flags(*laser, args.get<sol::optional<sol::table>>("flags"));

  const LuaCurvyLaser wrapper{*_stage, handle};
  bind_laser_task(*ctx, args, EntityHandle{handle}, sol::make_object(ctx->lua(), wrapper));
  return wrapper;
}

LuaParametricLaser LuaStage::spawn_laser_parametric(sol::table args) const {
  auto* ctx = LuaContext::ref_from_lua(sol::state_view(args.lua_state()));
  if (!ctx) {
    throw sol::error("LuaContext pointer absent");
  }
  const auto pos = LuaContext::parse_vec2(args["pos"]);
  if (!pos) {
    throw sol::error("ParametricLaser requires a starting position");
  }
  if (!args["rule"].is<LaserRule>()) {
    throw sol::error("ParametricLaser requires a valid 'rule' LaserRule");
  }
  const f32 timespan = args.get_or("timespan", 0.f);
  const i64 duration = args.get_or("duration_ticks", 0);
  const f32 width = args.get_or("width", 1.f);
  if (width <= 0.f) {
    throw sol::error("ParametricLaser width must be positive");
  }
  if (timespan <= 0.f || duration <= 0) {
    throw sol::error("ParametricLaser requires positive timespan and duration_ticks");
  }

  auto& rule = args["rule"].get<LaserRule>();

  const auto handle = _stage->spawn_parametric_laser(*pos, std::move(rule));
  auto* laser = _stage->entity_at(handle);
  kawa_assert(laser);
  laser->timespan = timespan;
  laser->speed = args.get_or("speed", 1.f);
  laser->timeshift = args.get_or("timeshift", 0.f);
  laser->duration_ticks = static_cast<u32>(duration);
  laser->width = width;
  laser->color = args.get_or("color", 0xFFFFFFFFu);
  laser->width_exponent = args.get_or("width_exponent", 1.f);
  laser->blend = parse_laser_blend(args);
  apply_laser_flags(*laser, args.get<sol::optional<sol::table>>("flags"));

  const LuaParametricLaser wrapper{*_stage, handle};
  bind_laser_task(*ctx, args, EntityHandle{handle}, sol::make_object(ctx->lua(), wrapper));
  return wrapper;
}

} // namespace kawa
