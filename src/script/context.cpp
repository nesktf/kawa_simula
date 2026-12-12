#include "script/context_impl.hpp"

#include "package/mod_loader.hpp"
#include "stage/entity_movement.hpp"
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

void register_core_api(sol::table api) {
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
                     const auto diffs = to_array<f64>({
                       easy.value_or(0.),
                       normal.value_or(0.),
                       hard.value_or(0.),
                       lunatic.value_or(0.),
                       extra.value_or(0.),
                       phantasm.value_or(0.),
                     });
                     kawa_todo("Load ctx.stage.difficulty()");
                     const u32 difficulty = 0;
                     kawa_assert((size_t)difficulty < diffs.size());
                     return diffs[difficulty];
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

sol::environment make_env(LuaContext& ctx, const sol::global_table& globals, const ModId& mod_id,
                          ZZIP_DIR* archive) {
  kawa_assert(archive);

  sol::environment env(ctx.lua(), sol::create, globals);
  env["_G"] = env;
  env.set_function("mod_id", [mod_id = mod_id]() -> std::string_view { return mod_id.as_view(); });

  sol::table api = env["kawa"];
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

} // namespace

LuaContext::LuaContext(LangStore& lang, SaveStore& save) :
    _lua(), _lang(lang), _save(save), _envs(), _rng(), _player(), _stage() {
  _lua.open_libraries(sol::lib::base, sol::lib::table, sol::lib::string, sol::lib::math,
                      sol::lib::coroutine, sol::lib::bit32, sol::lib::package);
  _tasks.init(_lua.lua_state());
}

void LuaContext::init_stage(PlayerEntity& player, Stage& stage, u64 rng_seed) {
  _player = &player;
  _stage = &stage;
  _rng.set_seed(rng_seed);
}

void LuaDeleter::operator()(LuaContext* lua) noexcept {
  delete lua;
}

LuaContext& LuaContext::ref_from_lua(sol::state_view lua) {
  void* self = lua["kawa"]["__ctx"].get_or<void*>(nullptr);
  if (!self) { // check just in case a mod tries to remove the pointer
    throw sol::error("LuaContext is not present in the Lua state");
  }
  return *static_cast<LuaContext*>(self);
}

u32 ScriptContext::init(LangStore& lang, SaveStore& saves, Span<const ModManifest> mods,
                        Vec<ModId>& errored) {
  kawa_assert(!_ctx);
  _ctx.reset(new LuaContext(lang, saves));

  // lua apis
  auto api = _ctx->lua().create_named_table("kawa");
  register_core_api(api);
  LuaContext::register_task_api(*_ctx);
  LuaContext::register_player_api(*_ctx);
  LuaContext::register_boss_api(*_ctx);
  LuaContext::register_item_api(*_ctx);
  LuaContext::register_laser_api(*_ctx);
  LuaContext::register_enemy_api(*_ctx);
  LuaContext::register_projectile_api(*_ctx);
  LuaContext::register_stage_api(*_ctx);
  LuaContext::register_draw_api(*_ctx);
  api["__ctx"] = static_cast<void*>(_ctx.get()); // for apis that can't access the LuaContext

  // set mod specific environments
  auto globals = _ctx->lua().globals();
  u32 count = 0;
  for (const auto& mod : mods) {
    auto file = open_zip_file(mod.archive.get(), mod.entrypoint.c_str());
    kawa_assert(file); // the package loader should have checked that the entrypoint exists

    auto [it, _] =
      _ctx->_envs.insert_or_assign(mod.id, make_env(*_ctx, globals, mod.id, mod.archive.get()));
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
    ++count;
  }
  return count;
}

void ScriptContext::reset() {
  _ctx.reset();
}

void ScriptContext::on_stage_load(Stage& stage) {
  KAWA_UNUSED(stage);
  kawa_assert(_ctx);
  // make sure to clear the previous stage tasks
  _ctx->tasks().clear();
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
