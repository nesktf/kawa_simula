#pragma once

#include "script/context_impl.hpp"

namespace kawa {

class LuaTask {
public:
  LuaTask(TaskHandle handle, TaskManager& manager);

public:
  void cancel() const;
  bool is_alive() const;
  const char* status() const;

  sol::object bind(sol::object entity) const;
  void defer(sol::protected_function fn) const;

  sol::object events() const;
  sol::object name() const;
  void set_name(std::string_view name) const;

public:
  TaskHandle handle() const noexcept { return _handle; }

private:
  TaskHandle _handle;
  Ref<TaskManager> _manager;
};

class LuaEvent {
public:
  LuaEvent(EventHandle handle, TaskManager& manager);

public:
  void signal(sol::variadic_args args) const;
  void signal_once(sol::variadic_args args) const;
  void cancel() const;
  bool is_signaled() const;
  u32 signal_count() const;

public:
  EventHandle handle() const noexcept { return _handle; }

private:
  EventHandle _handle;
  Ref<TaskManager> _manager;
};

} // namespace kawa
