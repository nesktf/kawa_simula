#pragma once
// opaque types to avoid including sol2 where it is not needed

#include "core.hpp"

#include <sol/forward.hpp>

namespace kawa {

static constexpr size_t LUA_VIEW_SIZE = 40; // sizeof(sol::state_view)
static constexpr size_t LUA_FUNC_SIZE = 32; // sizeof(sol::protected_function)

KAWA_SIZED_HANDLE(LuaFuncStorage, LUA_FUNC_SIZE, 8);

// always valid function ref
class LuaFuncRef {
public:
  static Optional<LuaFuncRef> from_object(sol::object obj);

public:
  explicit LuaFuncRef(sol::protected_function func);
  ~LuaFuncRef() noexcept;
  LuaFuncRef(LuaFuncRef&& other) noexcept;
  LuaFuncRef& operator=(LuaFuncRef&& other) noexcept;
  KAWA_NO_COPY(LuaFuncRef);

public:
  LuaFuncRef& assign(sol::protected_function func);

  sol::protected_function func() const;

  bool moved_from() const noexcept;

private:
  LuaFuncStorageBuff _storage;
};

} // namespace kawa
