#pragma once

#include "util/identifier.hpp"

#include <sol/forward.hpp>

#include <zzip/zzip.h>

namespace kawa {

// static constexpr size_t LUA_VIEW_SIZE = 40; // sizeof(sol::state_view)
static constexpr size_t LUA_FUNC_SIZE = 32; // sizeof(sol::protected_function)

KAWA_SIZED_HANDLE(LuaFuncStorage, LUA_FUNC_SIZE, 8);

// always valid function ref (opaque to avoid including sol)
class LuaFuncRef {
public:
  static Optional<LuaFuncRef> from_object(const sol::object& obj);

public:
  explicit LuaFuncRef(const sol::protected_function& func);
  ~LuaFuncRef() noexcept;
  LuaFuncRef(LuaFuncRef&& other) noexcept;
  LuaFuncRef& operator=(LuaFuncRef&& other) noexcept;
  LuaFuncRef(const LuaFuncRef& other) noexcept;
  LuaFuncRef& operator=(const LuaFuncRef& other) noexcept;

public:
  LuaFuncRef& assign(const sol::protected_function& func);

  sol::protected_function func() const;

  bool moved_from() const noexcept;

private:
  LuaFuncStorageBuff _storage;
};

class LuaZipReader {
public:
  LuaZipReader(ZZIP_FILE* fp);

public:
  auto read_file(lua_State* L, const std::string& cname)
    -> Expected<sol::protected_function, std::string>;

private:
  ZZIP_FILE* _fp;
  char _buff[2048];
  bool _error;
};

class LuaContext;

struct LuaDeleter {
  void operator()(LuaContext* lua) noexcept; // to avoid including sol
};

using UnqLuaContext = Unq<LuaContext, LuaDeleter>;

class LangStore;
class SaveStore;
class ModManifest;
class TaskManager;
class Stage;
struct InputState;
class EntityHandle;

class ScriptContext {
public:
  ScriptContext() noexcept : _ctx() {}

public:
  u32 init(LangStore& lang, SaveStore& saves, Span<const ModManifest> mods, Vec<ModId>& errored);
  void reset();
  void on_stage_load(Stage& stage, u64 seed);
  void on_stage_unload(Stage& stage);
  void on_player_tick(Stage& stage, const InputState& input);
  void on_item_collect(Stage& stage, const EntityHandle& item, f32 value);
  sol::state_view lua() const;
  TaskManager& tasks();

private:
  UnqLuaContext _ctx;
};

} // namespace kawa
