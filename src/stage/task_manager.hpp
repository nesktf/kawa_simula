#pragma once

#include "core.hpp"

#include <sol/forward.hpp>

namespace kawa {

KAWA_NON_NULL_ENUM_HANDLE(TaskHandle, TASK_HANDLE_NONE, u32, -1);
KAWA_NON_NULL_ENUM_HANDLE(EventHandle, EVENT_HANDLE_NONE, u32, -1);

class EntityHandle;
class ScriptContext;

enum class TaskStatus : u8 {
  Running = 0,
  Suspended,
  Dead,
};

enum class EventWaitKind : u8 {
  WaitFor = 0,
  WaitOnce,
  WaitOrDie,
  WaitOther,
  SpawnWhen,
  SpawnAfter,
  CancelWhen,
  CancelAfter,
};

class TaskManager {
public:
  class Scheduler;

  struct SchedulerDelete {
    void operator()(Scheduler* sch) const noexcept;
  };

  using SchedPtr = Unq<Scheduler, SchedulerDelete>;

public:
  TaskManager();

  KAWA_ROF_DEFAULT_NO_COPY(TaskManager);

public:
  void init(lua_State* L);
  void reset();

public:
  sol::state_view lua() const;

  EventHandle create_event();

  void signal_event(EventHandle handle, const sol::variadic_args& args);
  void signal_event(EventHandle handle);
  void signal_event(EventHandle handle, const sol::variadic_results& args);
  bool signal_event_once(EventHandle handle, const sol::variadic_args& args);
  void cancel_event(EventHandle handle);

  bool event_signaled(EventHandle handle) const;
  bool event_canceled(EventHandle handle) const;
  u32 event_signal_count(EventHandle handle) const;
  sol::variadic_results event_payload(EventHandle handle) const;

public:
  TaskHandle spawn_immediate(const sol::protected_function& func, const sol::variadic_args& args,
                             NullTaskHandle parent = {});
  TaskHandle spawn_immediate(const sol::protected_function& func,
                             const sol::variadic_results& args, NullTaskHandle parent = {});

  TaskHandle spawn_delayed(const sol::protected_function& func, const sol::variadic_args& args,
                           u64 delay_ticks, NullTaskHandle parent = {});
  TaskHandle spawn_delayed(const sol::protected_function& func, const sol::variadic_results& args,
                           u64 delay_ticks, NullTaskHandle parent = {});

  TaskHandle spawn_on_event(const sol::protected_function& func, const sol::variadic_args& args,
                            EventHandle event, EventWaitKind kind, NullTaskHandle parent = {});
  TaskHandle spawn_on_event(const sol::protected_function& func, const sol::variadic_results& args,
                            EventHandle event, EventWaitKind kind, NullTaskHandle parent = {});

  bool task_alive(TaskHandle handle) const;
  TaskStatus task_status(TaskHandle handle) const;
  std::string_view task_name(TaskHandle handle) const;
  void set_task_name(TaskHandle handle, std::string_view name);
  EventHandle task_finished_event(TaskHandle handle) const;

  void cancel_task(TaskHandle handle);

  void add_defer(TaskHandle handle, const sol::protected_function& func);

  void bind_entity(TaskHandle handle, const EntityHandle& entity);
  void cancel_bound_tasks(const EntityHandle& entity);

  NullTaskHandle current_task() const;

public:
  void set_delay_wait(TaskHandle handle, u64 ticks);
  void set_event_wait(TaskHandle handle, EventHandle event, EventWaitKind kind,
                      Optional<u32> timeout_ticks);
  void set_subtasks_wait(TaskHandle handle);
  void set_stall_wait(TaskHandle handle);
  bool has_live_subtasks(TaskHandle handle) const;

  void subscribe_cancel(EventHandle event, TaskHandle target, bool after_cancel);

  void tick();
  void clear();
  u64 tick_count() const;

private:
  SchedPtr _scheduler;
};

} // namespace kawa
