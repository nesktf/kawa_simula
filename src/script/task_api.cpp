#include "script/context_impl.hpp"

#include "util/logger.hpp"

#include <sol/sol.hpp>

#include <lauxlib.h>
#include <lua.h>

#include <cmath>
#include <limits>
#include <string>

namespace kawa {

namespace {

// TODO: make sure the functions with signature int(lua_State*) don't leak exceptions

template<bool once>
int on_task_wait(lua_State* L) {
  auto* ctx = LuaContext::ref_from_lua(L);
  if (!ctx) {
    return luaL_error(L, "LuaContext not present in script state");
  }
  auto& manager = ctx->tasks();
  const auto curr = manager.current_task();
  if (!curr) {
    return luaL_error(L, "waiting needs a running task");
  }

  if (!sol::stack::check<LuaEvent>(L, 1)) {
    return luaL_error(L, "task_wait_for expects an Event");
  }
  const auto event = sol::stack::get<LuaEvent>(L, 1);

  Optional<u32> timeout;
  if (const auto raw = sol::stack::check_get<i64>(L, 2)) {
    timeout = static_cast<u32>(ran::clamp<i64>(*raw, 0, std::numeric_limits<u32>::max()));
  }

  const auto push_status = [L](const char* status) {
    sol::stack::push(L, status);
    sol::stack::push(L, 0);
  };

  if (manager.event_canceled(event.handle())) {
    push_status("canceled");
    return 2;
  }

  if (once && manager.event_signal_count(event.handle()) > 0) {
    push_status("signaled");
    const auto payload = manager.event_payload(event.handle());
    for (const auto& val : payload) {
      sol::stack::push(L, val);
    }
    return 2 + static_cast<int>(payload.size());
  }

  if (timeout && *timeout == 0) {
    push_status("timeout");
    return 2;
  }

  const auto kind = once ? EventWaitKind::WaitOnce : EventWaitKind::WaitFor;
  manager.set_event_wait(*curr, event.handle(), kind, timeout);
  return lua_yield(L, 0);
}

int on_wait_other(lua_State* L) {
  auto* ctx = LuaContext::ref_from_lua(L);
  if (!ctx) {
    return luaL_error(L, "LuaContext not present in script state");
  }
  auto& manager = ctx->tasks();
  const auto curr = manager.current_task();
  if (!curr) {
    return luaL_error(L, "waiting needs a running task");
  }

  if (!sol::stack::check<LuaTask>(L, 1)) {
    return luaL_error(L, "task_wait_other expects a Task");
  }
  const auto other = sol::stack::get<LuaTask>(L, 1);

  const auto finished = manager.task_finished_event(other.handle());
  if (manager.event_signaled(finished) || manager.event_canceled(finished)) {
    sol::stack::push(L, 0);
    return 1;
  }

  manager.set_event_wait(*curr, finished, EventWaitKind::WaitOther, nullopt);
  return lua_yield(L, 0);
}

int on_wait_subtasks(lua_State* L) {
  auto* ctx = LuaContext::ref_from_lua(L);
  if (!ctx) {
    return luaL_error(L, "LuaContext not present in script state");
  }

  auto& manager = ctx->tasks();
  const auto curr = manager.current_task();
  if (!curr) {
    return luaL_error(L, "waiting needs a running task");
  }

  if (!manager.has_live_subtasks(*curr)) {
    sol::stack::push(L, 0);
    return 1;
  }

  manager.set_subtasks_wait(*curr);
  return lua_yield(L, 0);
}

} // namespace

LuaTask::LuaTask(TaskHandle handle, TaskManager& manager) : _handle(handle), _manager(manager) {
  kawa_assert(handle != TASK_HANDLE_NONE);
}

void LuaTask::cancel() const {
  _manager->cancel_task(_handle);
}

bool LuaTask::is_alive() const {
  return _manager->task_alive(_handle);
}

const char* LuaTask::status() const {
  switch (_manager->task_status(_handle)) {
    case TaskStatus::Running:
      return "running";
    case TaskStatus::Suspended:
      return "suspended";
    case TaskStatus::Dead:
      return "dead";
  }
  return "dead";
}

sol::object LuaTask::bind(sol::object entity) const {
  if (!entity.is<LuaEntity>()) {
    throw sol::error("Task:bind expects an entity");
  }
  auto& base = entity.as<LuaEntity&>();
  if (!is_alive()) {
    throw sol::error("Task:bind called on a dead task");
  }
  _manager->bind_entity(_handle, base.handle());
  return entity;
}

void LuaTask::defer(sol::protected_function fn) const {
  _manager->add_defer(_handle, fn);
}

sol::object LuaTask::events() const {
  const auto finished = _manager->task_finished_event(_handle);
  auto lua = _manager->lua();
  auto table = lua.create_table();
  table["finished"] = LuaEvent{finished, *_manager};
  return table;
}

sol::object LuaTask::name() const {
  const auto name = _manager->task_name(_handle);
  if (name.empty()) {
    return sol::nil;
  }
  return sol::make_object(_manager->lua(), std::string(name));
}

void LuaTask::set_name(std::string_view name) const {
  _manager->set_task_name(_handle, name);
}

LuaEvent::LuaEvent(EventHandle handle, TaskManager& manager) : _handle(handle), _manager(manager) {
  kawa_assert(handle != EVENT_HANDLE_NONE);
}

void LuaEvent::signal(sol::variadic_args args) const {
  _manager->signal_event(_handle, args);
}

void LuaEvent::signal_once(sol::variadic_args args) const {
  _manager->signal_event_once(_handle, args);
}

void LuaEvent::cancel() const {
  _manager->cancel_event(_handle);
}

bool LuaEvent::is_signaled() const {
  return _manager->event_signaled(_handle);
}

u32 LuaEvent::signal_count() const {
  return _manager->event_signal_count(_handle);
}

void LuaContext::register_task_api(LuaContext& ctx) {
  sol::table api = ctx.lua()["kawa"];

  // clang-format off
  api.new_usertype<LuaEvent>("Event",
    sol::no_constructor,
    "signal",       &LuaEvent::signal,
    "signal_once",  &LuaEvent::signal_once,
    "cancel",       &LuaEvent::cancel,
    "is_signaled",  &LuaEvent::is_signaled,
    "signal_count", sol::property(&LuaEvent::signal_count)
  );

  api.new_usertype<LuaTask>("Task",
    sol::no_constructor,
    "cancel",   &LuaTask::cancel,
    "is_alive", &LuaTask::is_alive,
    "status",   &LuaTask::status,
    "defer",    &LuaTask::defer,
    "bind",     &LuaTask::bind,
    "events",   sol::property(&LuaTask::events),
    "name",     sol::property(&LuaTask::name, &LuaTask::set_name)
  );
  // clang-format on

  api.set_function("create_event", [&ctx](sol::this_state s) -> sol::object {
    auto& manager = ctx.tasks();
    const auto handle = manager.create_event();
    return sol::make_object(s, LuaEvent{handle, manager});
  });

  const auto on_immediate_spawn = [&ctx](bool is_subtask) {
    return [&ctx, is_subtask](sol::this_state s, sol::protected_function func,
                              sol::variadic_args args) -> sol::object {
      auto& manager = ctx.tasks();
      NullTaskHandle parent;
      if (is_subtask) {
        parent = manager.current_task();
        if (!parent) {
          throw sol::error("subtask spawners must have a parent task active");
        }
      }

      const auto handle = manager.spawn_immediate(func, args, parent);
      return sol::make_object(s, LuaTask{handle, manager});
    };
  };

  api.set_function("spawn_task", on_immediate_spawn(false));
  api.set_function("spawn_subtask", on_immediate_spawn(true));

  const auto on_delayed_spawn = [&ctx](bool is_subtask) {
    return [&ctx, is_subtask](sol::this_state s, i64 ticks, sol::protected_function func,
                              sol::variadic_args args) -> sol::object {
      auto& manager = ctx.tasks();
      if (ticks < 0) {
        return sol::nil;
      }

      NullTaskHandle parent;
      if (is_subtask) {
        parent = manager.current_task();
        if (!parent) {
          throw sol::error("subtask spawners must have a parent task active");
        }
      }

      const auto handle = manager.spawn_delayed(func, args, static_cast<u64>(ticks), parent);
      return sol::make_object(s, LuaTask{handle, manager});
    };
  };

  api.set_function("spawn_delayed_task", on_delayed_spawn(false));
  api.set_function("spawn_delayed_subtask", on_delayed_spawn(true));

  const auto on_event_spawn = [&ctx](EventWaitKind event_kind, bool is_subtask) {
    return [&ctx, event_kind, is_subtask](sol::this_state s, LuaEvent event,
                                          sol::protected_function func,
                                          sol::variadic_args args) -> sol::object {
      sol::state_view lua(s);
      auto& manager = ctx.tasks();

      NullTaskHandle parent;
      if (is_subtask) {
        parent = manager.current_task();
        if (!parent) {
          throw sol::error("subtask spawners must have a parent task active");
        }
      }

      const auto handle = manager.spawn_on_event(func, args, event.handle(), event_kind, parent);
      return sol::make_object(s, LuaTask{handle, manager});
    };
  };

  api.set_function("spawn_task_when", on_event_spawn(EventWaitKind::SpawnWhen, false));
  api.set_function("spawn_subtask_when", on_event_spawn(EventWaitKind::SpawnWhen, true));
  api.set_function("spawn_task_after", on_event_spawn(EventWaitKind::SpawnAfter, false));
  api.set_function("spawn_subtask_after", on_event_spawn(EventWaitKind::SpawnAfter, true));

  const auto on_task_cancel = [&ctx](bool after_cancel) {
    return [&ctx, after_cancel](LuaEvent event, LuaTask target) {
      ctx.tasks().subscribe_cancel(event.handle(), target.handle(), after_cancel);
    };
  };

  api.set_function("cancel_task_when", on_task_cancel(false));
  api.set_function("cancel_task_after", on_task_cancel(true));

  api.set_function("task_current", [&ctx](sol::this_state s) -> sol::object {
    auto& manager = ctx.tasks();
    const auto current = manager.current_task();
    if (!current) {
      return sol::nil;
    }
    return sol::make_object(s, LuaTask{*current, manager});
  });

  api.set_function("task_bind", [&ctx](sol::object entity) -> sol::object {
    auto& manager = ctx.tasks();
    const auto current = manager.current_task();
    if (!current) {
      throw sol::error("kawa.task_bind called outside of a task");
    }
    if (!entity.is<LuaEntity>()) {
      throw sol::error("kawa.task_bind expects an entity");
    }
    manager.bind_entity(*current, entity.as<LuaEntity&>().handle());
    return entity;
  });

  api.set_function("task_defer", [&ctx](sol::protected_function func) {
    auto& manager = ctx.tasks();
    if (auto curr = manager.current_task()) {
      manager.add_defer(*curr, func);
    } else {
      kawa_warn("kawa.task_defer called outside of a task");
    }
  });

  api.set_function("task_yield", sol::yielding([&ctx]() {
                     auto& manager = ctx.tasks();
                     const auto curr = manager.current_task();
                     if (!curr) {
                       throw sol::error("yielding must be done from a running task");
                     }
                     manager.set_delay_wait(*curr, 1);
                   }));

  api.set_function("task_wait", sol::yielding([&ctx](i64 ticks) {
                     auto& manager = ctx.tasks();
                     const auto curr = manager.current_task();
                     if (!curr) {
                       throw sol::error("yielding must be done from a running task");
                     }
                     const u64 delay = ticks <= 0 ? 1 : static_cast<u64>(ticks);
                     manager.set_delay_wait(*curr, delay);
                   }));

  api.set_function("task_wait_secs", sol::yielding([&ctx](f64 secs) {
                     auto& manager = ctx.tasks();
                     const auto curr = manager.current_task();
                     if (!curr) {
                       throw sol::error("yielding must be done from a running task");
                     }
                     const auto converted =
                       static_cast<i64>(std::llround(secs * static_cast<f64>(TICKRATE)));
                     const u64 delay = converted <= 0 ? 1 : static_cast<u64>(converted);
                     manager.set_delay_wait(*curr, delay);
                   }));

  api.set_function("task_wait_or_die", sol::yielding([&ctx](LuaEvent event) {
                     auto& manager = ctx.tasks();
                     const auto curr = manager.current_task();
                     if (!curr) {
                       throw sol::error("yielding must be done from a running task");
                     }
                     if (manager.event_canceled(event.handle())) {
                       manager.cancel_task(*curr);
                     } else {
                       manager.set_event_wait(*curr, event.handle(), EventWaitKind::WaitOrDie,
                                              nullopt);
                     }
                   }));

  api.set_function("task_stall", sol::yielding([&ctx]() {
                     auto& manager = ctx.tasks();
                     const auto curr = manager.current_task();
                     if (!curr) {
                       throw sol::error("yielding must be done from a running task");
                     }
                     manager.set_stall_wait(*curr);
                   }));

  // all the task_wait_* funcs yield conditionally, so these need to manipulate the stack directly
  api.set_function("task_wait_for", &on_task_wait<false>);
  api.set_function("task_wait_once", &on_task_wait<true>);
  api.set_function("task_wait_other", &on_wait_other);
  api.set_function("task_wait_subtasks", &on_wait_subtasks);
}

} // namespace kawa
