#include "script/lua_types.hpp"

#include <sol/sol.hpp>

namespace kawa {

struct LuaFuncStorage {
  sol::protected_function func;
};

KAWA_CHECK_HANDLE(LuaFuncStorage);

Optional<LuaFuncRef> LuaFuncRef::from_object(sol::object obj) {
  if (obj.is<sol::protected_function>()) {
    sol::protected_function func = obj.as<sol::protected_function>();
    if (func.valid()) {
      return Optional<LuaFuncRef>{in_place, func};
    }
  }
  return nullopt;
}

LuaFuncRef::LuaFuncRef(sol::protected_function func) {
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

LuaFuncRef& LuaFuncRef::assign(sol::protected_function func) {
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

} // namespace kawa
