#include "script/context_impl.hpp"

#include "assets/asset_manager.hpp"
#include "input/input_manager.hpp"
#include "model/entity_type.hpp"
#include "model/registry.hpp"
#include "model/stage_type.hpp"
#include "package/mod_loader.hpp"
#include "script/draw_api.hpp"
#include "script/enemy_api.hpp"
#include "script/item_api.hpp"
#include "script/laser_api.hpp"
#include "script/player_api.hpp"
#include "script/proj_api.hpp"
#include "script/stage_api.hpp"
#include "stage/entities.hpp"
#include "util/logger.hpp"
#include "util/rng.hpp"

template<>
struct sol::is_automagical<kawa::Vec2f32> : std::true_type {};

namespace kawa {

struct LuaFuncStorage {
  sol::protected_function func;
};

KAWA_CHECK_HANDLE(LuaFuncStorage);

Optional<LuaFuncRef> LuaFuncRef::from_object(const sol::object& obj) {
  if (obj.is<sol::protected_function>()) {
    sol::protected_function func = obj.as<sol::protected_function>();
    if (func.valid()) {
      return {in_place, func};
    }
  }
  return nullopt;
}

LuaFuncRef::LuaFuncRef(const sol::protected_function& func) {
  kawa_assert(func.valid());
  _storage.construct(func);
}

LuaFuncRef::~LuaFuncRef() noexcept {
  _storage.destroy();
}

LuaFuncRef::LuaFuncRef(LuaFuncRef&& other) noexcept {
  _storage.construct(std::move(other._storage->func));
  other._storage.destroy();
}

sol::protected_function LuaFuncRef::func() const {
  kawa_assert(!moved_from());
  return _storage->func;
}

LuaFuncRef& LuaFuncRef::assign(const sol::protected_function& func) {
  kawa_assert(func.valid());
  _storage->func = func;
  return *this;
}

LuaFuncRef& LuaFuncRef::operator=(LuaFuncRef&& other) noexcept {
  if (this != &other) {
    _storage->func = std::move(other._storage->func);
    other._storage->func = {};
  }
  return *this;
}

LuaFuncRef::LuaFuncRef(const LuaFuncRef& other) noexcept {
  kawa_assert(!other.moved_from());
  _storage.construct(other.func());
}

LuaFuncRef& LuaFuncRef::operator=(const LuaFuncRef& other) noexcept {
  kawa_assert(!other.moved_from());
  if (this != &other) {
    _storage->func = other._storage->func;
  }
  return *this;
}

bool LuaFuncRef::moved_from() const noexcept {
  return !_storage->func.valid();
}

LuaZipReader::LuaZipReader(ZZIP_FILE* fp) : _fp(fp), _buff(), _error(false) {}

auto LuaZipReader::read_file(lua_State* L, const std::string& cname)
  -> Expected<sol::protected_function, std::string> {
  kawa_assert(L);

  const lua_Reader reader = +[](lua_State* L, void* user, size_t* size) -> const char* {
    auto& self = *static_cast<LuaZipReader*>(user);
    KAWA_UNUSED(L);
    const auto n = zzip_file_read(self._fp, self._buff, sizeof(self._buff));
    if (n < 0) {
      self._error = true;
      *size = 0;
      return nullptr;
    }
    if (n == 0) {
      *size = 0;
      return nullptr;
    }
    *size = static_cast<size_t>(n);
    return self._buff;
  };

  const DeferFn pop_def = [&]() {
    lua_pop(L, 1); // make sure to pop the error/function from the stack
  };

  _error = false;
  const int status = lua_load(L, reader, this, cname.c_str(), "t");
  if (status != 0 || _error) {
    const char* err = lua_tostring(L, -1);
    return {unexpect, err};
  }
  return {in_place, L, -1};
}

Optional<Vec2f32> LuaContext::parse_vec2(sol::object obj) {
  if (obj.is<Vec2f32>()) {
    return obj.as<Vec2f32>();
  }
  if (obj.is<sol::table>()) {
    auto t = obj.as<sol::table>();
    sol::optional<f32> x = t["x"];
    sol::optional<f32> y = t["y"];
    if (x && y) {
      return Vec2f32{*x, *y};
    }
    sol::optional<f32> r = t["real"];
    sol::optional<f32> im = t["imag"];
    if (r && im) {
      return Vec2f32{*r, *im};
    }
  }
  return nullopt;
}

Optional<Cmplxf32> LuaContext::parse_cmplx(sol::object obj) {
  if (obj.get_type() == sol::type::number) {
    return Cmplxf32{obj.as<f32>(), 0.f};
  }
  if (auto v = LuaContext::parse_vec2(obj)) {
    return Cmplxf32{v->x, v->y};
  }
  return nullopt;
}

Optional<SpriteOrAnim> LuaContext::parse_sprite_or_anim(sol::object obj) {
  if (obj.is<LuaSpriteRef>()) {
    return SpriteOrAnim::of_sprite(obj.as<LuaSpriteRef>().id);
  }
  if (obj.is<LuaAnimRef>()) {
    return SpriteOrAnim::of_anim(obj.as<LuaAnimRef>().id);
  }
  if (obj.get_type() == sol::type::number) {
    return SpriteOrAnim::of_sprite(static_cast<SpriteId>(obj.as<u32>()));
  }
  if (obj.get_type() == sol::type::string) {
    if (auto key = NamespacedKey::parse(obj.as<std::string_view>())) {
      return SpriteOrAnim::of_sprite(AssetManager::find_sprite(*key));
    }
  }
  return nullopt;
}

Optional<FontId> LuaContext::parse_font(sol::object obj) {
  if (obj.is<LuaFontRef>()) {
    return obj.as<LuaFontRef>().id;
  }
  if (obj.get_type() == sol::type::number) {
    return static_cast<FontId>(obj.as<u32>());
  }
  if (obj.get_type() == sol::type::string) {
    if (auto key = NamespacedKey::parse(obj.as<std::string_view>())) {
      return AssetManager::find_font(*key);
    }
  }
  return nullopt;
}

Optional<NamespacedKey> LuaContext::resolve_key(const Stage& stage, std::string_view id) {
  if (id.find(':') != std::string_view::npos) {
    return NamespacedKey::parse(id);
  }
  return NamespacedKey::resolve(stage.mod_id(), id);
}

void LuaContext::append_args(sol::variadic_results& out, sol::variadic_args args) {
  for (int i = 0; i < args.leftover_count(); ++i) {
    out.push_back(sol::stack::get<sol::object>(args.lua_state(), args.stack_index() + i));
  }
}

DrawLayer LuaContext::parse_layer(sol::optional<std::string_view> name) {
  if (!name) {
    return DrawLayer::Particle;
  }
  if (*name == "bg") {
    return DrawLayer::Bg;
  }
  if (*name == "enemy") {
    return DrawLayer::Enemy;
  }
  if (*name == "player") {
    return DrawLayer::Player;
  }
  if (*name == "bullet") {
    return DrawLayer::Bullet;
  }
  if (*name == "laser") {
    return DrawLayer::Laser;
  }
  if (*name == "overlay") {
    return DrawLayer::Overlay;
  }
  if (*name == "ui_bg") {
    return DrawLayer::UiBg;
  }
  if (*name == "ui") {
    return DrawLayer::Ui;
  }
  return DrawLayer::Particle;
}

BlendMode LuaContext::parse_blend(sol::optional<std::string_view> name) {
  if (!name) {
    return BlendMode::Alpha;
  }
  if (*name == "add") {
    return BlendMode::Add;
  }
  if (*name == "multiply") {
    return BlendMode::Multiply;
  }
  return BlendMode::Alpha;
}

Vec2f32 LuaContext::parse_scale(sol::object obj, Vec2f32 def) {
  if (!obj.valid() || obj.get_type() == sol::type::nil) {
    return def;
  }
  if (obj.get_type() == sol::type::number) {
    const f32 value = obj.as<f32>();
    return {value, value};
  }
  return parse_vec2(obj).value_or(def);
}

Optional<LangKey> LuaContext::parse_lang_key(const NamespacedKey& id, sol::object obj) {
  if (obj.get_type() != sol::type::string) {
    return nullopt;
  }
  return LangKey::resolve(id.mod_id(), obj.as<std::string_view>());
}

LangKey LuaContext::lang_key_or(const NamespacedKey& id, sol::object obj) {
  if (const auto key = parse_lang_key(id, obj)) {
    return *key;
  }
  return LangKey::of(id.mod_id().as_view(), "unknown");
}

namespace {

u32 pack_rgba(i32 r, i32 g, i32 b, i32 a) {
  const u32 cr = static_cast<u32>(ran::clamp(r, 0, 255));
  const u32 cg = static_cast<u32>(ran::clamp(g, 0, 255));
  const u32 cb = static_cast<u32>(ran::clamp(b, 0, 255));
  const u32 ca = static_cast<u32>(ran::clamp(a, 0, 255));
  return (cr << 24) | (cg << 16) | (cb << 8) | ca;
}

u32 pack_hsv(f32 h, f32 s, f32 v, i32 a) {
  h = std::fmod(std::fmod(h, 360.f) + 360.f, 360.f);
  s = ran::clamp(s, 0.f, 1.f);
  v = ran::clamp(v, 0.f, 1.f);

  const f32 c = v * s;
  const f32 x = c * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f));
  const f32 m = v - c;

  f32 r = 0.f, g = 0.f, b = 0.f;
  if (h < 60.f) {
    r = c;
    g = x;
  } else if (h < 120.f) {
    r = x;
    g = c;
  } else if (h < 180.f) {
    g = c;
    b = x;
  } else if (h < 240.f) {
    g = x;
    b = c;
  } else if (h < 300.f) {
    r = x;
    b = c;
  } else {
    r = c;
    b = x;
  }
  return pack_rgba(static_cast<i32>(std::round((r + m) * 255.f)),
                   static_cast<i32>(std::round((g + m) * 255.f)),
                   static_cast<i32>(std::round((b + m) * 255.f)), a);
}

void register_core_api(sol::table api, LuaContext& ctx) {
  api.set_function("color_rgb", [&](i32 r, i32 g, i32 b, sol::optional<i32> a) -> u32 {
    return pack_rgba(r, g, b, a.value_or(255));
  });
  api.set_function("color_hsv", [&](f32 h, f32 s, f32 v, sol::optional<i32> a) -> u32 {
    return pack_hsv(h, s, v, a.value_or(255));
  });
  api.set_function("tick_rate", []() -> u32 { return ::kawa::TICKRATE; });
  api.set_function("secs_to_ticks", [](f64 secs) -> i64 {
    return static_cast<i64>(std::llround(secs * static_cast<f64>(::kawa::TICKRATE)));
  });
  api.set_function("ticks_to_secs", [](i64 ticks) -> i64 {
    return static_cast<f64>(ticks) / static_cast<f64>(::kawa::TICKRATE);
  });
  api.set_function("lerp", [](f64 a, f64 b, f64 t) -> f64 { return a + (b - a) * t; });
  api.set_function("clamp", [](f64 v, f64 lo, f64 hi) -> f64 { return ran::clamp(v, lo, hi); });

  // clang-format off
  auto vec = api.new_usertype<Vec2f32>("Vec2",
    sol::no_constructor, // construct via vec2 or polar
    //sol::call_constructor, sol::constructors<Vec2f32(), Vec2f32(f32 x, f32 y)>{},
    "x", &Vec2f32::x,
    "y", &Vec2f32::y,
    "real", sol::property([](const Vec2f32& v) { return v.x; }, [](Vec2f32& v, f32 x){ v.x = x; }),
    "imag", sol::property([](const Vec2f32& v) { return v.y; }, [](Vec2f32& v, f32 y){ v.y = y; })

#if 0 // use ranmath operators, make sure sol::is_automagical<kaw::Vec2f32>::value == true
    ,
    sol::meta_function::addition, [](const Vec2f32& a, const Vec2f32& b) { return a + b; },
    sol::meta_function::subtraction, [](const Vec2f32& a, const Vec2f32& b) { return a - b; },
    sol::meta_function::unary_minus, [](const Vec2f32& a) { return Vec2f32{-a.x, -a.y}; },
    sol::meta_function::multiplication,
            sol::overload([](const Vec2f32& a, f32 s) { return Vec2f32{a.x * s, a.y * s}; },
                          [](f32 s, const Vec2f32& a) { return Vec2f32{a.x * s, a.y * s}; },
                          [](const Vec2f32& a, const Vec2f32& b) {
                            // cmplx mult
                            return Vec2f32{a.x * b.x - a.y * b.y, a.x * b.y + a.y * b.x};
                          }),
    sol::meta_function::division,
           [](const Vec2f32& a, f32 s) { return Vec2f32{a.x / s, a.y / s}; },
    sol::meta_function::equal_to,
           [](const Vec2f32& a, const Vec2f32& b) { return a.x == b.x && a.y == b.y; }
#endif
  );
  api["Cmplx"] = vec;
  // clang-format on

  api.set_function("vec2", [](f32 x, f32 y) { return Vec2f32{x, y}; });
  api.set_function("polar",
                   [](f32 r, f32 ang) { return Vec2f32{r * ran::cos(ang), r * ran::sin(ang)}; });
  api.set_function("dist", [](const Vec2f32& a, const Vec2f32& b) { return ran::length(b - a); });
  api.set_function("dist2",
                   [](const Vec2f32& a, const Vec2f32& b) { return ran::length2(b - a); });
  api.set_function("angle_to", [](const Vec2f32& a, const Vec2f32& b) {
    return ran::atan2(b.y - a.y, b.x - a.x);
  });

  api.set_function("difficulty_value",
                   [&](sol::optional<f64> easy, sol::optional<f64> normal, sol::optional<f64> hard,
                       sol::optional<f64> lunatic, sol::optional<f64> extra,
                       sol::optional<f64> phantasm) -> f64 {
                     if (!ctx.stage()) {
                       throw sol::error("Unbound stage");
                     }
                     const auto diffs = to_array<f64>({
                       easy.value_or(0.),
                       normal.value_or(0.),
                       hard.value_or(0.),
                       lunatic.value_or(0.),
                       extra.value_or(0.),
                       phantasm.value_or(0.),
                     });
                     const auto diff = ctx.stage()->difficulty();
                     kawa_assert((size_t)diff < diffs.size());
                     return diffs[(size_t)diff];
                   });

  // clang-format off
  api.new_usertype<MovementState>("MoveParams",
    sol::no_constructor,
    "set_vel", &MovementState::set_vel,
    "set_acc", &MovementState::set_acc,
    "set_ret", [](MovementState& m, sol::object ret) -> MovementState& {
      return m.set_ret(LuaContext::parse_cmplx(ret).value_or(Cmplxf32{1.f}));
    },
    "set_attr", [](MovementState& m, sol::object target, sol::object attr,
                   sol::optional<f32> exp) -> MovementState& {
      return m.set_attr(LuaContext::parse_vec2(target).value_or(Vec2f32{}),
                        LuaContext::parse_cmplx(attr).value_or(Cmplxf32{}),
                        exp.value_or(1.f)
      );
    });
  // clang-format on
  api.set_function("ent_move", [](sol::table opts) -> MovementState {
    MovementState m;
    if (auto v = LuaContext::parse_vec2(opts["vel"])) {
      m.set_vel(v->x, v->y);
    }
    if (auto a = LuaContext::parse_vec2(opts["acc"])) {
      m.set_acc(a->x, a->y);
    }
    if (auto r = LuaContext::parse_cmplx(opts["ret"])) {
      m.set_ret(*r);
    }
    if (auto attr = LuaContext::parse_cmplx(opts["attr"])) {
      const auto pt = LuaContext::parse_vec2(opts["attr_point"]).value_or(Vec2f32{});
      const f32 exp = opts.get_or("attr_exp", 1.f);
      m.set_attr(pt, *attr, exp);
    }
    return m;
  });
  // clang-format off
  api.set_function("ent_move_linear", sol::overload(
    [](f32 vx, f32 vy) { return MovementState::linear({vx, vy});},
    [](sol::object v) {
      return MovementState::linear(LuaContext::parse_vec2(v).value_or(Vec2f32{}));
    }
  ));
  // clang-format on
  api.set_function("ent_move_accel", [](sol::object vel, sol::object acc) {
    return MovementState::accel(LuaContext::parse_vec2(vel).value_or(Vec2f32{}),
                                LuaContext::parse_vec2(acc).value_or(Vec2f32{}));
  });
  api.set_function("ent_move_damp", [](sol::object vel, sol::object ret) {
    return MovementState::dampen(LuaContext::parse_vec2(vel).value_or(Vec2f32{}),
                                 LuaContext::parse_cmplx(ret).value_or(Cmplxf32{1.f}));
  });
  api.set_function("ent_move_lerp", [](sol::object vel0, sol::object vel1, sol::object ret) {
    return MovementState::lerp(LuaContext::parse_vec2(vel0).value_or(Vec2f32{}),
                               LuaContext::parse_vec2(vel1).value_or(Vec2f32{}),
                               LuaContext::parse_cmplx(ret).value_or(Cmplxf32{1.f}));
  });
  api.set_function("ent_move_lerp_hl", [](sol::object vel0, sol::object vel1, f32 hl) {
    return MovementState::lerp_hl(LuaContext::parse_vec2(vel0).value_or(Vec2f32{}),
                                  LuaContext::parse_vec2(vel1).value_or(Vec2f32{}), hl);
  });
  api.set_function("ent_move_lerp_boost", [](sol::object vel, f32 boost) {
    return MovementState::lerp_boost(LuaContext::parse_vec2(vel).value_or(Vec2f32{}), boost);
  });
  api.set_function("ent_move_to", [](sol::object target, sol::object vel, sol::object attr,
                                     sol::optional<sol::object> ret, sol::optional<f32> exp) {
    const Cmplxf32 r = ret ? LuaContext::parse_cmplx(*ret).value_or(Cmplxf32{0.f}) : Cmplxf32{0.f};
    return MovementState::to_target(LuaContext::parse_vec2(target).value_or(Vec2f32{}),
                                    LuaContext::parse_vec2(vel).value_or(Vec2f32{}),
                                    LuaContext::parse_cmplx(attr).value_or(Cmplxf32{0.f}), r,
                                    exp.value_or(1.f));
  });
  api.set_function("ent_move_from_to", [](sol::object origin, sol::object target, sol::object attr,
                                          sol::optional<sol::object> ret, sol::optional<f32> exp) {
    const Cmplxf32 r = ret ? LuaContext::parse_cmplx(*ret).value_or(Cmplxf32{0.f}) : Cmplxf32{0.f};
    return MovementState::from_to(LuaContext::parse_vec2(origin).value_or(Vec2f32{}),
                                  LuaContext::parse_vec2(target).value_or(Vec2f32{}),
                                  LuaContext::parse_cmplx(attr).value_or(Cmplxf32{0.f}), r,
                                  exp.value_or(1.f));
  });

  api.new_usertype<LuaSpriteRef>("Sprite", sol::no_constructor);
  api.new_usertype<LuaAnimRef>("Anim", sol::no_constructor);
  api.new_usertype<LuaFontRef>("Font", sol::no_constructor);

  api.new_usertype<LaserRule>("LaserRule", sol::no_constructor);
  api.set_function("laser_rule_linear", [](sol::object vel_obj) -> LaserRule {
    const auto vel = LuaContext::parse_vec2(vel_obj);
    if (!vel) {
      throw sol::error("laser_rule_linear requires a vel vector");
    }
    return LaserRule::make_linear(*vel);
  });
  api.set_function("laser_rule_accel", [](sol::object vel_obj, sol::object acc_obj) -> LaserRule {
    const auto vel = LuaContext::parse_vec2(vel_obj);
    const auto acc = LuaContext::parse_vec2(acc_obj);
    if (!vel || !acc) {
      throw sol::error("laser_rule_accel requires vel and acc vectors");
    }
    return LaserRule::make_accel(*vel, *acc);
  });
  api.set_function("laser_rule_sine",
                   [](sol::object vel_obj, sol::object amplitude_obj, f32 freq,
                      sol::optional<f32> phase) -> LaserRule {
                     const auto vel = LuaContext::parse_vec2(vel_obj);
                     const auto amplitude = LuaContext::parse_vec2(amplitude_obj);
                     if (!vel || !amplitude) {
                       throw sol::error("laser_rule_sine requires vel and amplitude vectors");
                     }
                     return LaserRule::make_sine(*vel, *amplitude, freq, phase.value_or(0.f));
                   });
  api.set_function(
    "laser_rule_sine_expanding",
    [](sol::object vel_obj, f32 amplitude, f32 freq, sol::optional<f32> phase) -> LaserRule {
      const auto vel = LuaContext::parse_vec2(vel_obj);
      if (!vel) {
        throw sol::error("laser_rule_sine_expanding requires a vel vector");
      }
      return LaserRule::make_sine_exp(*vel, amplitude, freq, phase.value_or(0.f));
    });
  api.set_function(
    "laser_rule_arc",
    [](sol::object radius_obj, f32 turn_speed, sol::optional<f32> time_ofs) -> LaserRule {
      const auto radius = LuaContext::parse_vec2(radius_obj);
      if (!radius) {
        throw sol::error("laser_rule_arc requires a radius vector");
      }
      return LaserRule::make_arc(*radius, turn_speed, time_ofs.value_or(0.f));
    });
  api.set_function("laser_rule", [](sol::protected_function func) -> LaserRule {
    return LaserRule::from_func(func);
  });

  // clang-format off
  api.new_usertype<LuaStage>("Stage",
    sol::no_constructor,
    "width",                  sol::property(&LuaStage::width),
    "height",                 sol::property(&LuaStage::height),
    "center",                 sol::property(&LuaStage::center),
    "ticks",                  sol::property(&LuaStage::ticks),
    "difficulty",             sol::property([](const LuaStage& s) { return (u8)s.difficulty(); }),
    "viewport",               sol::property(&LuaStage::viewport),
    "events",                 sol::property(&LuaStage::events),
    "bounds",                 &LuaStage::bounds,
    "in_bounds",              &LuaStage::in_bounds,
    "shake",                  &LuaStage::shake,
    "clear_hazards",          &LuaStage::clear_hazards,
    "bookmark",               &LuaStage::bookmark,
    "show_title",             &LuaStage::show_title,
    "finish",                 &LuaStage::finish,
    "clear_lasers",           &LuaStage::clear_lasers,
    "clear_projs",            &LuaStage::clear_projs,
    "nearest_enemy",          &LuaStage::nearest_enemy,
    "enemies_in_radius",      &LuaStage::enemies_in_radius,
    "get_boss",               &LuaStage::get_boss,
    "collect_all_items",      &LuaStage::collect_all_items,
    "spawn_enemy",            &LuaStage::spawn_enemy,
    "spawn_proj",             &LuaStage::spawn_proj,
    "spawn_proj_n",           &LuaStage::spawn_proj_n,
    "spawn_shot",             &LuaStage::spawn_shot,
    "spawn_shot_n",           &LuaStage::spawn_shot_n,
    "spawn_item",             &LuaStage::spawn_item,
    "spawn_items",            &LuaStage::spawn_items,
    "spawn_particle",         &LuaStage::spawn_particle,
    "spawn_particle_n",       &LuaStage::spawn_particle_n,
    "spawn_sprite",           &LuaStage::spawn_sprite,
    "spawn_text",             &LuaStage::spawn_text,
    "spawn_laser_line",       &LuaStage::spawn_laser_line,
    "spawn_laser_curvy",      &LuaStage::spawn_laser_curvy,
    "spawn_laser_parametric", &LuaStage::spawn_laser_parametric
  );

  api.new_usertype<LuaPlayer>("Player",
    sol::no_constructor,
    "pos",          sol::property(&LuaPlayer::pos, &LuaPlayer::set_pos),
    "vel",          sol::property(&LuaPlayer::vel),
    "focus_delta",  sol::property(&LuaPlayer::focus_delta),
    "is_focused",   sol::property(&LuaPlayer::is_focused),
    "is_shooting",  sol::property(&LuaPlayer::is_shooting),
    "is_bombing",   sol::property(&LuaPlayer::is_bombing),
    "lives",        sol::property(&LuaPlayer::lives),
    "bombs",        sol::property(&LuaPlayer::bombs),
    "power",        sol::property(&LuaPlayer::power),
    "score",        sol::property(&LuaPlayer::score),
    "graze",        sol::property(&LuaPlayer::graze),
    "invuln_ticks", sol::property(&LuaPlayer::invuln_ticks),
    "events",       sol::property(&LuaPlayer::events),
    "set_invuln",   &LuaPlayer::set_invuln,
    "add_score",    &LuaPlayer::add_score,
    "add_power",    &LuaPlayer::add_power,
    "is_alive",     &LuaPlayer::is_alive
  );
  api.set_function("current_stage",  &LuaStage::current_stage);
  api.set_function("current_player", &LuaPlayer::current_player);


  api.new_usertype<LuaEnemy>("Enemy",
    sol::no_constructor,
    sol::base_classes, sol::bases<LuaEntity>(),
    "pos",          sol::property(&LuaEnemy::pos, &LuaEnemy::set_pos),
    "hp",           sol::property(&LuaEnemy::hp, &LuaEnemy::set_hp),
    "max_hp",       sol::property(&LuaEnemy::max_hp),
    "events",       sol::property(&LuaEnemy::events),
    "set_sprite",   &LuaEnemy::set_sprite,
    "set_movement", &LuaEnemy::set_movement,
    "kill",         &LuaEnemy::kill,
    "is_alive",     &LuaEnemy::is_alive
  );

  api.new_usertype<LuaProjectile>("Projectile",
    sol::no_constructor,
    sol::base_classes, sol::bases<LuaEntity>(),
    "pos",          sol::property(&LuaProjectile::pos, &LuaProjectile::set_pos),
    "scale",        sol::property(&LuaProjectile::scale, &LuaProjectile::set_scale),
    "rot",          sol::property(&LuaProjectile::rot, &LuaProjectile::set_rot),
    "ang_speed",    sol::property(&LuaProjectile::ang_speed, &LuaProjectile::set_ang_speed),
    "color",        sol::property(&LuaProjectile::color, &LuaProjectile::set_color),
    "age",          sol::property(&LuaProjectile::age),
    "events",       sol::property(&LuaProjectile::events),
    "set_sprite",   &LuaProjectile::set_sprite,
    "set_movement", &LuaProjectile::set_movement,
    "clear",        &LuaProjectile::clear,
    "kill",         &LuaProjectile::kill,
    "is_alive",     &LuaProjectile::is_alive
  );

  api.new_usertype<LuaItem>("Item",
    sol::no_constructor,
    sol::base_classes, sol::bases<LuaEntity>(),
    "pos",              sol::property(&LuaItem::pos, &LuaItem::set_pos),
    "scale",            sol::property(&LuaItem::scale, &LuaItem::set_scale),
    "color",            sol::property(&LuaItem::color, &LuaItem::set_color),
    "auto_collect",     sol::property(&LuaItem::auto_collect, &LuaItem::set_auto_collect),
    "events",           sol::property(&LuaItem::events),
    "set_sprite",       &LuaItem::set_sprite,
    "set_movement",     &LuaItem::set_movement,
    "magnet_to_player", &LuaItem::magnet_to_player,
    "kill",             &LuaItem::kill,
    "is_alive",         &LuaItem::is_alive
  );

  api.new_usertype<LuaVisualSprite>("VisualSprite",
    sol::no_constructor,
    sol::base_classes, sol::bases<LuaEntity>(),
    "pos",          sol::property(&LuaVisualSprite::pos, &LuaVisualSprite::set_pos),
    "scale",        sol::property(&LuaVisualSprite::scale, &LuaVisualSprite::set_scale),
    "rot",          sol::property(&LuaVisualSprite::rot, &LuaVisualSprite::set_rot),
    "ang_speed",    sol::property(&LuaVisualSprite::ang_speed, &LuaVisualSprite::set_ang_speed),
    "color",        sol::property(&LuaVisualSprite::color, &LuaVisualSprite::set_color),
    "alpha",        sol::property(&LuaVisualSprite::alpha, &LuaVisualSprite::set_alpha),
    "visible",      sol::property(&LuaVisualSprite::visible, &LuaVisualSprite::set_visible),
    "events",       sol::property(&LuaVisualSprite::events),
    "set_sprite",   &LuaVisualSprite::set_sprite,
    "set_movement", &LuaVisualSprite::set_movement,
    "show",         &LuaVisualSprite::show,
    "hide",         &LuaVisualSprite::hide,
    "kill",         &LuaVisualSprite::kill,
    "is_alive",     &LuaVisualSprite::is_alive
  );

  api.new_usertype<LuaVisualText>("VisualText",
    sol::no_constructor,
    sol::base_classes, sol::bases<LuaEntity>(),
    "text",     sol::property(&LuaVisualText::text, &LuaVisualText::set_text),
    "pos",      sol::property(&LuaVisualText::pos, &LuaVisualText::set_pos),
    "scale",    sol::property(&LuaVisualText::scale, &LuaVisualText::set_scale),
    "rot",      sol::property(&LuaVisualText::rot, &LuaVisualText::set_rot),
    "color",    sol::property(&LuaVisualText::color, &LuaVisualText::set_color),
    "alpha",    sol::property(&LuaVisualText::alpha, &LuaVisualText::set_alpha),
    "visible",  sol::property(&LuaVisualText::visible, &LuaVisualText::set_visible),
    "events",   sol::property(&LuaVisualText::events),
    "set_text", &LuaVisualText::set_text,
    "show",     &LuaVisualText::show,
    "hide",     &LuaVisualText::hide,
    "kill",     &LuaVisualText::kill,
    "is_alive", &LuaVisualText::is_alive
  );

  api.new_usertype<LuaLaserLine>("LaserLine",
    sol::no_constructor,
    sol::base_classes, sol::bases<LuaEntity>(),
    "pos",              sol::property(&LuaLaserLine::pos, &LuaLaserLine::set_pos),
    "width",            sol::property(&LuaLaserLine::width, &LuaLaserLine::set_width),
    "color",            sol::property(&LuaLaserLine::color, &LuaLaserLine::set_color),
    "collision_active", sol::property(&LuaLaserLine::collision_active),
    "age",              sol::property(&LuaLaserLine::age),
    "events",           sol::property(&LuaLaserLine::events),
    "set_endpoints",    &LuaLaserLine::set_endpoints,
    "set_pos_angle",    &LuaLaserLine::set_pos_angle,
    "clear",            &LuaLaserLine::clear,
    "kill",             &LuaLaserLine::kill,
    "is_alive",         &LuaEntity::is_alive
  );

  api.new_usertype<LuaCurvyLaser>("CurvyLaser",
    sol::no_constructor,
    sol::base_classes, sol::bases<LuaEntity>(),
    "pos",              sol::property(&LuaCurvyLaser::pos, &LuaCurvyLaser::set_pos),
    "width",            sol::property(&LuaCurvyLaser::width, &LuaCurvyLaser::set_width),
    "color",            sol::property(&LuaCurvyLaser::color, &LuaCurvyLaser::set_color),
    "collision_active", sol::property(&LuaCurvyLaser::collision_active),
    "age",              sol::property(&LuaCurvyLaser::age),
    "events",           sol::property(&LuaCurvyLaser::events),
    "set_movement",     &LuaCurvyLaser::set_movement,
    "clear",            &LuaCurvyLaser::clear,
    "kill",             &LuaCurvyLaser::kill,
    "is_alive",         &LuaEntity::is_alive
  );

  api.new_usertype<LuaParametricLaser>("ParametricLaser",
    sol::no_constructor,
    sol::base_classes, sol::bases<LuaEntity>(),
    "pos",              sol::property(&LuaParametricLaser::pos, &LuaParametricLaser::set_pos),
    "width",            sol::property(&LuaParametricLaser::width, &LuaParametricLaser::set_width),
    "color",            sol::property(&LuaParametricLaser::color, &LuaParametricLaser::set_color),
    "collision_active", sol::property(&LuaParametricLaser::collision_active),
    "age",              sol::property(&LuaParametricLaser::age),
    "events",           sol::property(&LuaParametricLaser::events),
    "pos_at",           &LuaParametricLaser::pos_at,
    "clear",            &LuaParametricLaser::clear,
    "kill",             &LuaParametricLaser::kill,
    "is_alive",         &LuaEntity::is_alive
  );


  // this one is used by task_bind
  api.new_usertype<LuaEntity>("__Entity",
    sol::no_constructor,
    "is_alive", &LuaEntity::is_alive
  );
  // clang-format on
}

Optional<std::string> call_str_fmt(sol::this_state s, std::string_view str,
                                   sol::variadic_args va) {
  sol::state_view lua(s);
  sol::protected_function str_format = lua["string"]["format"];
  auto res = str_format(str, va);
  if (!res.valid()) {
    return nullopt;
  }
  return {in_place, res.get<std::string>()};
};

template<LogLevel lvl>
auto make_logger(const ModId& mod_id) {
  return [mod_id = mod_id](sol::this_state s, std::string_view str, sol::variadic_args va) {
    if (va.size() == 0) {
      ::kawa::Logger::log_fmt(lvl, "[{}] {}", mod_id.as_view(), str);
    } else if (auto res = call_str_fmt(s, str, va)) {
      ::kawa::Logger::log_fmt(lvl, "[{}] {}", mod_id.as_view(), *res);
    }
  };
}

auto make_custom_require(sol::environment env, const ModId& mod_id, ZZIP_DIR* archive) {
  kawa_assert(archive);
  auto loaded = env.create_named("loaded");
  env.create_named("package");

  return [env, loaded, archive, mod_id = mod_id](sol::this_state s,
                                                 std::string modname) mutable -> sol::object {
    sol::state_view lua(s);
    sol::object cached = loaded[modname];
    if (cached.valid() && cached.is<sol::table>()) {
      return cached;
    }
    std::string zip_path = modname;
    std::replace(zip_path.begin(), zip_path.end(), '.', '/');
    zip_path.append(".lua");

    auto file = open_zip_file(archive, zip_path.c_str());
    if (!file) {
      throw sol::error(
        fmt::format("Lua module '{}' not found in mod '{}'", modname, mod_id.as_view()));
    }

    LuaZipReader reader(file->get());
    const auto cname = fmt::format("@{}:{}", mod_id.as_view(), zip_path);
    auto mod = reader.read_file(lua.lua_state(), cname);
    if (!mod) {
      throw sol::error(
        fmt::format("Lua module '{}' not found in mod '{}'", modname, mod_id.as_view()));
    }

    sol::set_environment(env, *mod);
    auto res = (*mod)();
    if (!res.valid()) {
      sol::error e = res;
      throw sol::error(fmt::format("error loading module '{}': '{}'", modname, e.what()));
    }

    sol::object ret = res.get_type() == sol::type::none || res.get_type() == sol::type::nil
                      ? sol::make_object(lua, true)
                      : sol::object(res);
    loaded[modname] = ret;
    return ret;
  };
}

auto make_translate_wrapper(LuaContext& ctx, const ModId& mod_id) {
  return [&ctx, mod_id = mod_id](sol::this_state s, std::string_view key,
                                 sol::variadic_args va) -> std::string {
    const auto lang_key = [&]() -> Optional<LangKey> {
      auto p = key.find_first_of(".");
      if (p != std::string_view::npos) {
        // XXXX.YYYY.ZZZZ we check if XXXX is a mod id
        const auto id = ModId::parse(key.substr(0, p));
        // if not an active mod, it means we have <mod_id>.XXXX.YYYY.ZZZZ
        if (id && ctx.mod_exists(*id)) {
          return LangKey::resolve(*id, key.substr(p + 1));
        }
      } // else we have just XXXX, assume it means <mod_id>.XXXX
      return LangKey::resolve(mod_id.as_view(), key);
    }();
    if (!lang_key) {
      return std::string(key);
    }

    auto found = ctx.lang().lookup(*lang_key);
    if (!found) {
      return std::string(key);
    }
    if (va.size() == 0) {
      return std::string(*found);
    } else if (auto res = call_str_fmt(s, *found, va)) {
      return *std::move(res);
    }
    return std::string(key);
  };
}

template<typename T, auto finder>
auto asset_finder(const ModId& mod_id) {
  return [mod_id = mod_id](std::string_view id) -> T {
    if (const auto parsed = NamespacedKey::parse(id)) {
      return T{finder(*parsed)};
    }
    if (const auto resolved = NamespacedKey::resolve(mod_id, id)) {
      return T{finder(*resolved)};
    }
    return T{};
  };
}

sol::environment make_env(LuaContext& ctx, const sol::global_table& globals, const ModId& mod_id,
                          ZZIP_DIR* archive, Vec<RegistrationEntry>& regs) {
  kawa_assert(archive);

  sol::environment env(ctx.lua(), sol::create, globals);
  env["_G"] = env;
  env.set_function("mod_id", [mod_id = mod_id]() -> std::string_view { return mod_id.as_view(); });

  sol::table api = ctx.lua().create_table();
  sol::table api_mt = ctx.lua().create_table();
  api_mt["__index"] = globals["kawa"];
  api[sol::metatable_key] = api_mt;
  env["kawa"] = api;
  api.set_function("mod_id", [mod_id = mod_id]() -> std::string_view { return mod_id.as_view(); });

  api.set_function("find_sprite", asset_finder<LuaSpriteRef, AssetManager::find_sprite>(mod_id));
  api.set_function("find_anim", asset_finder<LuaAnimRef, AssetManager::find_anim>(mod_id));
  api.set_function("find_font", asset_finder<LuaFontRef, AssetManager::find_font>(mod_id));

  // TODO: audio
  api.set_function("bgm_play", [](sol::object) {});
  api.set_function("bgm_stop", []() {});
  api.set_function("sfx_play", [](sol::object) {});
  api.set_function("sfx_stop", []() {});

  api.set_function("register_player",
                   [&regs, mod_id = mod_id](std::string_view id, sol::table args) {
                     const auto key = NamespacedKey::resolve(mod_id, id);
                     if (!key) {
                       throw sol::error("Invalid player id");
                     }
                     regs.emplace_back(RegistrationEntry::TYPE_PLAYER, *key, args);
                   });
  api.set_function("register_enemy",
                   [&regs, mod_id = mod_id](std::string_view id, sol::table args) {
                     const auto key = NamespacedKey::resolve(mod_id, id);
                     if (!key) {
                       throw sol::error("Invalid enemy id");
                     }
                     regs.emplace_back(RegistrationEntry::TYPE_ENEMY, *key, args);
                   });
  api.set_function("register_item",
                   [&regs, mod_id = mod_id](std::string_view id, sol::table args) {
                     const auto key = NamespacedKey::resolve(mod_id, id);
                     if (!key) {
                       throw sol::error("Invalid item id");
                     }
                     regs.emplace_back(RegistrationEntry::TYPE_ITEM, *key, args);
                   });
  api.set_function("register_stage",
                   [&regs, mod_id = mod_id](std::string_view id, sol::table args) {
                     const auto key = NamespacedKey::resolve(mod_id, id);
                     if (!key) {
                       throw sol::error("Invalid stage id");
                     }
                     regs.emplace_back(RegistrationEntry::TYPE_STAGE, *key, args);
                   });
  api.set_function("register_story",
                   [&regs, mod_id = mod_id](std::string_view id, sol::table args) {
                     const auto key = NamespacedKey::resolve(mod_id, id);
                     if (!key) {
                       throw sol::error("Invalid story id");
                     }
                     regs.emplace_back(RegistrationEntry::TYPE_STORY, *key, args);
                   });
  api.set_function("register_boss",
                   [&regs, mod_id = mod_id](std::string_view id, sol::table args) {
                     const auto key = NamespacedKey::resolve(mod_id, id);
                     if (!key) {
                       throw sol::error("Invalid boss id");
                     }
                     regs.emplace_back(RegistrationEntry::TYPE_BOSS, *key, args);
                   });
  api.set_function("register_spellcard",
                   [&regs, mod_id = mod_id](std::string_view id, sol::table args) {
                     const auto key = NamespacedKey::resolve(mod_id, id);
                     if (!key) {
                       throw sol::error("Invalid spellcard id");
                     }
                     regs.emplace_back(RegistrationEntry::TYPE_SPELLCARD, *key, args);
                   });
  api.set_function("register_multiboss",
                   [&regs, mod_id = mod_id](std::string_view id, sol::table args) {
                     const auto key = NamespacedKey::resolve(mod_id, id);
                     if (!key) {
                       throw sol::error("Invalid boss id");
                     }
                     regs.emplace_back(RegistrationEntry::TYPE_BOSS, *key, args);
                   });

  api.set_function("log_verbose", make_logger<LogLevel::Verbose>(mod_id));
  api.set_function("log_info", make_logger<LogLevel::Info>(mod_id));
  api.set_function("log_debug", make_logger<LogLevel::Debug>(mod_id));
  api.set_function("log_warn", make_logger<LogLevel::Warn>(mod_id));
  api.set_function("log_error", make_logger<LogLevel::Error>(mod_id));

  api.set_function("translate", make_translate_wrapper(ctx, mod_id));
  api.set_function("get_locale", [&ctx]() -> std::string { return ctx.lang().locale; });

// TODO: load data from SaveStore
#if 0
  const auto load_data = [&](std::string key, sol::optional<sol::object> def) -> sol::object {
  };
  api.set_function("load_data", load_data);

  api.set_function("save_data", [&](std::string key, sol::object value) {});

  api.set_function("delete_data", [&](std::string key) {});
#endif

  api.set_function("rng_float", [&]() { return ctx.rng().next_f64(); });
  api.set_function("rng_sfloat", [&]() { return ctx.rng().next_sf64(); });
  api.set_function("rng_range", [&](f64 a, f64 b) { return ctx.rng().range_f64(a, b); });
  api.set_function("rng_int", [&](i64 a, i64 b) { return ctx.rng().range_i64(a, b); });
  api.set_function("rng_bool", [&]() { return ctx.rng().next_bool(); });
  api.set_function("rng_chance", [&](f64 p) { return ctx.rng().chance(p); });
  api.set_function("rng_sign", [&]() { return ctx.rng().sign(); });
  api.set_function("rng_angle", [&]() { return ctx.rng().angle(); });
  api.set_function("rng_dir", [&]() { return ctx.rng().dir(); });

  env.set_function("require", make_custom_require(env, mod_id, archive));

  return env;
}

void clean_env(sol::environment env) {
  const auto register_error = [](std::string_view id, sol::table args) {
    KAWA_UNUSED(id);
    KAWA_UNUSED(args);
    throw sol::error("You can't register entities after stage initialization");
  };
  // we need to replace every register_* function otherwise we would have a dangling pointer
  sol::table api = env["kawa"];
  api.set_function("register_player", register_error);
  api.set_function("register_enemy", register_error);
  api.set_function("register_item", register_error);
  api.set_function("register_story", register_error);
  api.set_function("register_stage", register_error);
  api.set_function("register_boss", register_error);
  api.set_function("register_multiboss", register_error);
  api.set_function("register_spellcard", register_error);
}

} // namespace

LuaContext::LuaContext(LangStore& lang, SaveStore& save) :
    _lua(), _lang(lang), _save(save), _envs(), _rng(), _player(), _stage() {
  _lua.open_libraries(sol::lib::base, sol::lib::table, sol::lib::string, sol::lib::math,
                      sol::lib::coroutine, sol::lib::bit32, sol::lib::package);
  _tasks.init(_lua.lua_state());
}

void LuaContext::init_stage(PlayerState& player, Stage& stage, u64 rng_seed) {
  _player = &player;
  _stage = &stage;
  _rng.set_seed(rng_seed);
}

void LuaDeleter::operator()(LuaContext* lua) noexcept {
  delete lua;
}

NullRef<LuaContext> LuaContext::ref_from_lua(sol::state_view lua) {
  void* self = lua["kawa"]["__ctx"].get_or<void*>(nullptr);
  return static_cast<LuaContext*>(self);
}

u32 ScriptContext::init(LangStore& lang, SaveStore& saves, Span<const ModManifest> mods,
                        Vec<ModId>& errored) {
  kawa_assert(!_ctx);
  _ctx.reset(new LuaContext(lang, saves));

  // lua apis
  auto api = _ctx->lua().create_named_table("kawa");
  register_core_api(api, *_ctx);
  LuaContext::register_task_api(*_ctx);
  LuaContext::register_draw_api(*_ctx);
  api["__ctx"] = static_cast<void*>(_ctx.get()); // for apis that can't access the LuaContext

  // set mod specific environments
  Vec<RegistrationEntry> regs;
  auto globals = _ctx->lua().globals();
  u32 count = 0;
  for (const auto& mod : mods) {
    auto file = open_zip_file(mod.archive.get(), mod.entrypoint.c_str());
    kawa_assert(file); // the package loader should have checked that the entrypoint exists

    auto [it, _] = _ctx->_envs.insert_or_assign(
      mod.id, make_env(*_ctx, globals, mod.id, mod.archive.get(), regs));
    LuaZipReader reader(file->get());
    const auto cname = fmt::format("@:{}", mod.entrypoint.c_str());
    auto entrypoint = reader.read_file(_ctx->lua(), cname);
    if (!entrypoint) {
      kawa_error("Failed to read entrypoint file for mod '{}': {}", mod.id.as_view(),
                 entrypoint.error());
      _ctx->_envs.erase(it);
      errored.push_back(mod.id);
      continue;
    }

    sol::set_environment(it->second, *entrypoint);
    auto res = (*entrypoint)();
    if (!res.valid()) {
      sol::error err = res;
      kawa_error("Failed to run entrypoint for mod '{}': {}", mod.id.as_view(), err.what());
      _ctx->_envs.erase(it);
      errored.push_back(mod.id);
      continue;
    }
    clean_env(it->second);
    kawa_debug("Mod '{}' registered successfully", mod.id.as_view());
    ++count;
  }

  // register entity types in the same order as the enum declaration
  // this is important, sometimes entity registration depends on existing entity ids
  // spellcards depend on boss ids, stages depend on player ids, stories depend on stage ids...
  std::sort(regs.begin(), regs.end(),
            [](const RegistrationEntry& a, const RegistrationEntry& b) -> bool {
              return (u32)a.type < (u32)b.type;
            });
  for (const auto& [type, id, args] : regs) {
    switch (type) {
      case RegistrationEntry::TYPE_ENEMY: {
        LuaContext::register_enemy(id, args);
      } break;
      case RegistrationEntry::TYPE_ITEM: {
        LuaContext::register_item(id, args);
      } break;
      case RegistrationEntry::TYPE_BOSS: {
        LuaContext::register_boss(id, args);
      } break;
      case RegistrationEntry::TYPE_PLAYER: {
        LuaContext::register_player(id, args);
      } break;
      case RegistrationEntry::TYPE_SPELLCARD: {
        LuaContext::register_spell(id, args);
      } break;
      case RegistrationEntry::TYPE_STAGE: {
        LuaContext::register_stage(id, args);
      } break;
      case RegistrationEntry::TYPE_STORY: {
        LuaContext::register_story(id, args);
      } break;
    }
  }
  return count;
}

void ScriptContext::reset() {
  _ctx.reset();
}

void ScriptContext::on_stage_load(Stage& stage, u64 seed) {
  kawa_assert(_ctx);
  _ctx->init_stage(stage.player(), stage, seed);

  if (const auto& setup = stage.player().shot().setup_task) {
    sol::variadic_results args;
    args.push_back(sol::make_object(_ctx->lua(), LuaPlayer{stage}));
    args.push_back(sol::make_object(_ctx->lua(), LuaStage{stage}));
    _ctx->tasks().spawn_immediate(setup->func(), args);
  }

  sol::variadic_results args;
  args.push_back(sol::make_object(_ctx->lua(), LuaStage{stage}));
  _ctx->tasks().spawn_immediate(stage.type().timeline(), args);
}

void ScriptContext::on_stage_unload(Stage& stage) {
  kawa_assert(_ctx);
  kawa_assert(_ctx->stage() == &stage);
  _ctx->tasks().clear();
  _ctx->_stage = nullptr;
  _ctx->_player = nullptr;
}

void ScriptContext::on_player_tick(Stage& stage, const InputState& input) {
  kawa_assert(_ctx);
  auto& player = stage.player();
  auto& tasks = _ctx->tasks();
  const auto lua = _ctx->lua();

  if (player.shot_task && !tasks.task_alive(*player.shot_task)) {
    player.shot_task.reset();
  }
  if (player.bomb_task && !tasks.task_alive(*player.bomb_task)) {
    player.bomb_task.reset();
    player.is_bombing = false;
  }

  if (!player.alive) {
    if (player.shot_task) {
      tasks.cancel_task(*player.shot_task);
      player.shot_task.reset();
    }
    player.is_shooting = false;
    return;
  }

  if (player.is_shooting) {
    tasks.signal_event(player.events().shoot);
    if (!player.shot_task) {
      sol::variadic_results args;
      args.push_back(sol::make_object(lua, LuaPlayer{stage}));
      args.push_back(sol::make_object(lua, LuaStage{stage}));
      player.shot_task = tasks.spawn_immediate(player.shot().shot_task(), args);
    }
  } else if (player.shot_task) {
    tasks.cancel_task(*player.shot_task);
    player.shot_task.reset();
  }

  if (input.just_pressed(InputAction::Bomb) && !player.is_bombing && player.bombs > 0) {
    player.deathbomb_ticks = 0;
    --player.bombs;
    player.is_bombing = true;
    player.invuln_ticks = std::max(player.invuln_ticks, player.bomb_duration);
    tasks.signal_event(player.events().bomb_used);
    stage.signal_player_bomb();
    sol::variadic_results args;
    args.push_back(sol::make_object(lua, LuaPlayer{stage}));
    args.push_back(sol::make_object(lua, LuaStage{stage}));
    player.bomb_task = tasks.spawn_immediate(player.shot().bomb_task(), args);
  }
}

void ScriptContext::on_item_collect(Stage& stage, const EntityHandle& item_handle, f32 value) {
  kawa_assert(_ctx);
  const auto h = item_handle.to_typed<EntityKind::Item>();
  kawa_assert(h);
  auto* item = stage.entity_at(*h);
  kawa_assert(item);
  auto& player = stage.player();
  auto& tasks = _ctx->tasks();
  const auto lua = _ctx->lua();
  const auto& item_type = item->type();

  if (item_type.on_collect) {
    auto result = item_type.on_collect->func()(LuaItem{stage, *h}, LuaPlayer{stage}, value);
    if (!result.valid()) {
      sol::error err = result;
      kawa_error("Item on_collect failed: {}", err.what());
    }
  }

  sol::variadic_results args;
  args.push_back(sol::make_object(lua, std::string(item_type.key().as_view())));
  args.push_back(sol::make_object(lua, value));
  tasks.signal_event(player.events().item_collected, args);
}

TaskManager& ScriptContext::tasks() {
  kawa_assert(_ctx);
  return _ctx->tasks();
}

sol::state_view ScriptContext::lua() const {
  kawa_assert(_ctx);
  return _ctx->lua();
}

} // namespace kawa
