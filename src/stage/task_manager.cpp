#include "stage/task_manager.hpp"

#include "script/context.hpp"
#include "stage/entities.hpp"
#include "util/logger.hpp"

#include <sol/sol.hpp>

#include <lua.h>

#include <algorithm>
#include <functional>
#include <limits>
#include <queue>
#include <string>
#include <utility>

namespace kawa {

namespace {

enum class WaitKind : u8 {
  None = 0,
  Delay,
  Event,
  Subtasks,
  Stalled,
};

enum class WakeKind : u8 {
  None = 0,
  EventSignaled,
  PayloadSignaled,
  EventCanceled,
  Timeout,
  Ticks,
  Spawn,
};

struct TaskData {
  sol::thread runner;
  int nargs = 0;
  EventHandle finished_event;
  std::string name{};
  Vec<TaskHandle> children{};
  Vec<sol::protected_function> defers{};
  sol::variadic_results wake_payload{};
  Optional<EntityHandle> bound_entity{};
  NullTaskHandle parent{};
  NullEventHandle wait_event{};
  TaskStatus status = TaskStatus::Suspended;
  WaitKind wait_kind = WaitKind::None;
  WakeKind wake_kind = WakeKind::None;
  u64 wait_start = 0;
  u64 deadline = 0;
  bool has_timeout = false;
  bool started = false;
  bool in_ready = false;
  bool pending_cancel = false;
};

struct TaskWaiter {
  TaskHandle task;
  EventWaitKind kind = EventWaitKind::WaitFor;
};

struct EventData {
  sol::variadic_results payload{};
  Vec<TaskWaiter> waiters{};
  u32 signal_count = 0;
  bool canceled = false;
};

using ReadyQueue = std::priority_queue<TaskHandle, Vec<TaskHandle>, std::greater<TaskHandle>>;

using TaskScheduler = TaskManager::Scheduler;

constexpr u64 add_ticks(u64 lhs, u64 rhs) {
  constexpr auto MAX_VAL = std::numeric_limits<u64>::max();
  return lhs > MAX_VAL - rhs ? MAX_VAL : lhs + rhs;
}

sol::variadic_results copy_args(sol::variadic_args args) {
  sol::variadic_results out;
  out.reserve(args.size());
  for (int i = 0; i < args.leftover_count(); ++i) {
    out.push_back(sol::stack::get<sol::object>(args.lua_state(), args.stack_index() + i));
  }
  return out;
}

} // namespace

class TaskManager::Scheduler {
public:
  Scheduler(sol::state_view lua) : _lua(lua) {}

  ~Scheduler() { clear(); }

  KAWA_NO_MOVE(Scheduler);
  KAWA_NO_COPY(Scheduler);

public:
  TaskData& task_at(TaskHandle handle) {
    kawa_assert(handle != TASK_HANDLE_NONE);
    const auto idx = static_cast<u32>(handle);
    kawa_assert(idx < _tasks.size());
    return _tasks[idx];
  }

  const TaskData& task_at(TaskHandle handle) const {
    kawa_assert(handle != TASK_HANDLE_NONE);
    const auto idx = static_cast<u32>(handle);
    kawa_assert(idx < _tasks.size());
    return _tasks[idx];
  }

  EventData& event_at(EventHandle handle) {
    kawa_assert(handle != EVENT_HANDLE_NONE);
    const auto idx = static_cast<u32>(handle);
    kawa_assert(idx < _events.size());
    return _events[idx];
  }

  const EventData& event_at(EventHandle handle) const {
    kawa_assert(handle != EVENT_HANDLE_NONE);
    const auto idx = static_cast<u32>(handle);
    kawa_assert(idx < _events.size());
    return _events[idx];
  }

  bool is_task_alive(TaskHandle handle) const {
    return task_at(handle).status != TaskStatus::Dead;
  }

  bool check_alive_subtasks(TaskHandle handle) const {
    for (const auto child : task_at(handle).children) {
      if (task_at(child).status != TaskStatus::Dead) {
        return true;
      }
    }
    return false;
  }

  EventHandle create_event() {
    const auto handle = static_cast<EventHandle>(_events.size());
    _events.emplace_back();
    return handle;
  }

  NullTaskHandle current_task() const noexcept { return _current_task; }

  u64 tick_count() const noexcept { return _ticks; }

public:
  TaskHandle spawn_immediate(sol::protected_function func, sol::variadic_results args,
                             NullTaskHandle parent);
  TaskHandle spawn_delayed(sol::protected_function func, sol::variadic_results args,
                           NullTaskHandle parent, u64 delay_ticks);
  TaskHandle spawn_on_event(sol::protected_function func, sol::variadic_results args,
                            EventHandle event, EventWaitKind kind, NullTaskHandle parent);

  void set_delay_wait(TaskHandle handle, u64 ticks);
  void set_event_wait(TaskHandle handle, EventHandle event, EventWaitKind kind,
                      Optional<u32> timeout_ticks);
  void set_subtasks_wait(TaskHandle handle);
  void set_stall_wait(TaskHandle handle);
  void subscribe_cancel(EventHandle event, TaskHandle target, bool after_cancel);

  void cancel_event(EventHandle handle);
  void signal_event(EventHandle handle, sol::variadic_results payload);
  void cancel_task(TaskHandle handle);
  void cancel_bound_tasks(const EntityHandle& entity);
  void clear();
  void tick();

  sol::state_view lua() const { return _lua; }

private:
  void _enqueue_ready(TaskHandle handle);
  void _wake_event_task(TaskHandle handle, WakeKind wake,
                        const sol::variadic_results& payload = {});
  void _maybe_wake_subtask_parent(TaskHandle child);
  void _run_lua(TaskHandle handle, int nargs);
  TaskHandle _create_task(sol::protected_function func, const sol::variadic_results& args,
                          NullTaskHandle parent);
  void _start_task(TaskHandle handle);
  void _resume_task(TaskHandle handle);
  void _finish_task(TaskHandle handle, bool canceled);

private:
  sol::state_view _lua;
  Vec<TaskData> _tasks;
  Vec<EventData> _events;
  Vec<TaskHandle> _active_tasks;
  ReadyQueue _ready_tasks;
  NullTaskHandle _current_task;
  u64 _ticks = 0;
};

void TaskManager::SchedulerDelete::operator()(Scheduler* sch) const noexcept {
  delete sch;
}

void TaskManager::init(lua_State* L) {
  kawa_assert(L);
  kawa_assert(!_scheduler, "Task manager already initialized");
  _scheduler.reset(new Scheduler(L));
}

void TaskManager::reset() {
  _scheduler.reset();
}

void TaskScheduler::_enqueue_ready(TaskHandle handle) {
  auto& task = task_at(handle);
  if (task.status == TaskStatus::Dead || task.in_ready) {
    return;
  }
  task.in_ready = true;
  _ready_tasks.push(handle);
}

void TaskScheduler::_wake_event_task(TaskHandle handle, WakeKind wake,
                                     const sol::variadic_results& payload) {
  auto& task = task_at(handle);
  if (task.status == TaskStatus::Dead || task.wait_kind != WaitKind::Event) {
    return;
  }

  task.wait_kind = WaitKind::None;
  task.wait_event.reset();
  task.has_timeout = false;
  task.wake_kind = wake;
  task.wake_payload = payload;

  _enqueue_ready(handle);
}

void TaskScheduler::_maybe_wake_subtask_parent(TaskHandle child) {
  const auto parent = task_at(child).parent;
  if (!parent) {
    return;
  }

  auto& parent_task = task_at(*parent);
  if (parent_task.status == TaskStatus::Dead || parent_task.wait_kind != WaitKind::Subtasks ||
      parent_task.in_ready) {
    return;
  }

  if (!check_alive_subtasks(*parent)) {
    parent_task.wait_kind = WaitKind::None;
    parent_task.wake_kind = WakeKind::Ticks;
    _enqueue_ready(*parent);
  }
}

void TaskScheduler::_run_lua(TaskHandle handle, int nargs) {
  const int status = [&]() {
    auto& task = task_at(handle);
    const auto prev = _current_task;
    _active_tasks.push_back(handle);
    _current_task = handle;
    const int status = lua_resume(task.runner.thread_state(), task.runner.lua_state(), nargs);
    _current_task = prev;
    _active_tasks.pop_back();
    return status;
  }();

  // running the task could reallocate the task vec
  auto& task = task_at(handle);
  if (task.status == TaskStatus::Dead) {
    return;
  }

  if (task.pending_cancel) {
    _finish_task(handle, true);
    return;
  }

  if (status == LUA_YIELD) {
    if (task.wait_kind == WaitKind::None && task.wake_kind == WakeKind::None && !task.in_ready) {
      task.wait_kind = WaitKind::Delay;
      task.wait_start = _ticks;
      task.deadline = add_ticks(_ticks, 1);
    }
    task.status = TaskStatus::Suspended;
    return;
  }

  if (status == LUA_OK) {
    _finish_task(handle, false);
    return;
  }

  lua_State* error_thread = task.runner.thread_state();
  auto error = sol::stack::get<sol::object>(error_thread, -1);
  const auto message =
    error.is<std::string>() ? error.as<std::string>() : std::string("unknown error");

  if (task.name.empty()) {
    kawa_error("Task #{} failed: {}", static_cast<u32>(handle), message);
  } else {
    kawa_error("Task '{}' failed: {}", task.name, message);
  }

  _finish_task(handle, true);
}

TaskHandle TaskScheduler::_create_task(sol::protected_function func,
                                       const sol::variadic_results& args, NullTaskHandle parent) {
  auto runner = sol::thread::create(_lua);
  lua_State* thread = runner.thread_state();

  kawa_assert(lua_checkstack(thread, static_cast<int>(args.size()) + 1));
  func.push(thread);
  const int nargs = static_cast<int>(args.size());
  for (const auto& arg : args) {
    sol::stack::push(thread, arg);
  }

  const auto handle = static_cast<TaskHandle>(_tasks.size());
  auto& task = _tasks.emplace_back(std::move(runner), nargs, create_event());

  if (parent) {
    kawa_assert(*parent != handle);
    auto& parent_task = task_at(*parent);
    if (parent_task.status != TaskStatus::Dead) {
      task.parent = parent;
      parent_task.children.push_back(handle);
    }
  }

  return handle;
}

void TaskScheduler::_start_task(TaskHandle handle) {
  auto& task = task_at(handle);
  if (task.status == TaskStatus::Dead || task.started) {
    return;
  }

  task.started = true;
  task.status = TaskStatus::Running;
  task.wait_kind = WaitKind::None;
  task.wait_event.reset();
  task.has_timeout = false;
  task.wake_kind = WakeKind::None;
  task.wake_payload.clear();

  const int nargs = task.nargs;
  task.nargs = 0;

  _run_lua(handle, nargs);
}

void TaskScheduler::_resume_task(TaskHandle handle) {
  auto& task = task_at(handle);
  if (task.status == TaskStatus::Dead) {
    return;
  }

  task.status = TaskStatus::Running;

  const auto wake = task.wake_kind;
  const u64 wait_start = task.wait_start;
  sol::variadic_results payload = std::move(task.wake_payload);
  task.wake_kind = WakeKind::None;
  task.wake_payload.clear();

  const u64 waited = _ticks >= wait_start ? _ticks - wait_start : 0;
  const auto ticks_waited = static_cast<lua_Integer>(waited);

  lua_State* thread = task.runner.thread_state();
  kawa_assert(lua_checkstack(thread, static_cast<int>(payload.size()) + 2));

  int nargs = 0;
  switch (wake) {
    case WakeKind::None:
    case WakeKind::Spawn:
      break;
    case WakeKind::EventSignaled:
      sol::stack::push(thread, "signaled");
      sol::stack::push(thread, ticks_waited);
      for (const auto& value : payload) {
        sol::stack::push(thread, value);
      }
      nargs = 2 + static_cast<int>(payload.size());
      break;
    case WakeKind::PayloadSignaled:
      sol::stack::push(thread, ticks_waited);
      for (const auto& value : payload) {
        sol::stack::push(thread, value);
      }
      nargs = 1 + static_cast<int>(payload.size());
      break;
    case WakeKind::EventCanceled:
      sol::stack::push(thread, "canceled");
      sol::stack::push(thread, ticks_waited);
      nargs = 2;
      break;
    case WakeKind::Timeout:
      sol::stack::push(thread, "timeout");
      sol::stack::push(thread, ticks_waited);
      nargs = 2;
      break;
    case WakeKind::Ticks:
      sol::stack::push(thread, ticks_waited);
      nargs = 1;
      break;
  }

  _run_lua(handle, nargs);
}

void TaskScheduler::_finish_task(TaskHandle handle, bool canceled) {
  auto& task = task_at(handle);
  if (task.status == TaskStatus::Dead) {
    return;
  }

  const auto finished_event = task.finished_event;
  task.status = TaskStatus::Dead;
  task.pending_cancel = false;
  task.in_ready = false;
  task.wait_kind = WaitKind::None;
  task.wait_event.reset();
  task.wake_kind = WakeKind::None;
  task.has_timeout = false;
  task.wake_payload.clear();
  task.bound_entity.reset();

  for (auto& event : _events) {
    std::erase_if(event.waiters,
                  [handle](const TaskWaiter& waiter) { return waiter.task == handle; });
  }

  task.runner.abandon();

  // children an defers could reallocate the task vec
  Vec<TaskHandle> children = std::move(task.children);
  Vec<sol::protected_function> defers = std::move(task.defers);
  task.children.clear();
  task.defers.clear();

  for (const auto child : children) {
    cancel_task(child);
  }

  if (!defers.empty()) {
    const auto previous = _current_task;
    _current_task.reset();
    for (auto it = defers.rbegin(); it != defers.rend(); ++it) {
      auto result = (*it)(canceled);
      if (!result.valid()) {
        sol::error err = result;
        kawa_error("Task #{} defer failed: {}", static_cast<u32>(handle), err.what());
      }
    }
    _current_task = previous;
  }

  if (canceled) {
    cancel_event(finished_event);
  } else {
    signal_event(finished_event, {});
  }

  _maybe_wake_subtask_parent(handle);
}

TaskHandle TaskScheduler::spawn_immediate(sol::protected_function func, sol::variadic_results args,
                                          NullTaskHandle parent) {
  const auto handle = _create_task(func, args, parent);
  _start_task(handle);
  return handle;
}

TaskHandle TaskScheduler::spawn_delayed(sol::protected_function func, sol::variadic_results args,
                                        NullTaskHandle parent, u64 delay_ticks) {
  const auto handle = _create_task(func, args, parent);
  auto& task = task_at(handle);
  task.wait_kind = WaitKind::Delay;
  task.wait_start = _ticks;
  task.deadline = add_ticks(_ticks, delay_ticks);
  task.status = TaskStatus::Suspended;
  return handle;
}

TaskHandle TaskScheduler::spawn_on_event(sol::protected_function func, sol::variadic_results args,
                                         EventHandle event, EventWaitKind kind,
                                         NullTaskHandle parent) {
  const auto handle = _create_task(func, args, parent);

  auto& ev = event_at(event);
  if (ev.canceled) {
    if (kind == EventWaitKind::SpawnAfter) {
      _start_task(handle);
    } else {
      _finish_task(handle, true);
    }
    return handle;
  }

  if (ev.signal_count > 0) {
    _start_task(handle);
    return handle;
  }

  auto& task = task_at(handle);
  task.wait_kind = WaitKind::Event;
  task.wait_event = event;
  task.status = TaskStatus::Suspended;
  ev.waiters.emplace_back(handle, kind);
  return handle;
}

void TaskScheduler::set_delay_wait(TaskHandle handle, u64 ticks) {
  auto& task = task_at(handle);
  kawa_assert(task.status != TaskStatus::Dead);

  task.status = TaskStatus::Suspended;
  task.wait_kind = WaitKind::Delay;
  task.wait_event.reset();
  task.has_timeout = false;
  task.wait_start = _ticks;
  task.deadline = add_ticks(_ticks, ticks);
  task.wake_kind = WakeKind::None;
}

void TaskScheduler::set_event_wait(TaskHandle handle, EventHandle event, EventWaitKind kind,
                                   Optional<u32> timeout_ticks) {
  auto& task = task_at(handle);
  kawa_assert(task.status != TaskStatus::Dead);

  task.status = TaskStatus::Suspended;
  task.wait_kind = WaitKind::Event;
  task.wait_event = event;
  task.wait_start = _ticks;
  task.has_timeout = timeout_ticks.has_value();
  task.deadline = timeout_ticks ? add_ticks(_ticks, *timeout_ticks) : 0;
  task.wake_kind = WakeKind::None;

  auto& ev = event_at(event);
  ev.waiters.emplace_back(handle, kind);

  if (ev.canceled) {
    std::erase_if(ev.waiters,
                  [handle](const TaskWaiter& waiter) { return waiter.task == handle; });
    _wake_event_task(handle, WakeKind::EventCanceled);
  }
}

void TaskScheduler::set_subtasks_wait(TaskHandle handle) {
  auto& task = task_at(handle);
  kawa_assert(task.status != TaskStatus::Dead);

  task.status = TaskStatus::Suspended;
  task.wait_kind = WaitKind::Subtasks;
  task.wait_event.reset();
  task.has_timeout = false;
  task.wait_start = _ticks;
  task.wake_kind = WakeKind::None;
}

void TaskScheduler::set_stall_wait(TaskHandle handle) {
  auto& task = task_at(handle);
  kawa_assert(task.status != TaskStatus::Dead);

  task.status = TaskStatus::Suspended;
  task.wait_kind = WaitKind::Stalled;
  task.wait_event.reset();
  task.has_timeout = false;
  task.wake_kind = WakeKind::None;
}

void TaskScheduler::subscribe_cancel(EventHandle event, TaskHandle target, bool after_cancel) {
  auto& task = task_at(target);
  kawa_assert(task.status != TaskStatus::Dead);

  auto& ev = event_at(event);
  if (ev.canceled) {
    if (after_cancel) {
      cancel_task(target);
    }
    return;
  }

  if (ev.signal_count > 0) {
    cancel_task(target);
    return;
  }

  ev.waiters.emplace_back(target,
                          after_cancel ? EventWaitKind::CancelAfter : EventWaitKind::CancelWhen);
}

void TaskScheduler::cancel_event(EventHandle handle) {
  auto& event = event_at(handle);
  if (event.canceled) {
    return;
  }

  event.canceled = true;
  event.payload.clear();

  Vec<TaskWaiter> waiters = std::move(event.waiters);
  event.waiters.clear();

  for (const auto& waiter : waiters) {
    if (task_at(waiter.task).status == TaskStatus::Dead) {
      continue;
    }

    switch (waiter.kind) {
      case EventWaitKind::WaitFor:
      case EventWaitKind::WaitOnce:
        _wake_event_task(waiter.task, WakeKind::EventCanceled);
        break;
      case EventWaitKind::WaitOrDie:
      case EventWaitKind::SpawnWhen:
      case EventWaitKind::CancelAfter:
        cancel_task(waiter.task);
        break;
      case EventWaitKind::WaitOther:
        _wake_event_task(waiter.task, WakeKind::Ticks);
        break;
      case EventWaitKind::SpawnAfter:
        _wake_event_task(waiter.task, WakeKind::Spawn);
        break;
      case EventWaitKind::CancelWhen:
        break;
    }
  }
}

void TaskScheduler::signal_event(EventHandle handle, sol::variadic_results payload) {
  auto& event = event_at(handle);
  if (event.canceled) {
    return;
  }

  ++event.signal_count;
  event.payload = std::move(payload);

  // copy before waing, callbacks could reallocate _events
  const auto snapshot = event.payload;

  Vec<TaskWaiter> waiters = std::move(event.waiters);
  event.waiters.clear();

  for (const auto& waiter : waiters) {
    if (task_at(waiter.task).status == TaskStatus::Dead) {
      continue;
    }

    switch (waiter.kind) {
      case EventWaitKind::WaitFor:
      case EventWaitKind::WaitOnce:
        _wake_event_task(waiter.task, WakeKind::EventSignaled, snapshot);
        break;
      case EventWaitKind::WaitOrDie:
        _wake_event_task(waiter.task, WakeKind::PayloadSignaled, snapshot);
        break;
      case EventWaitKind::WaitOther:
        _wake_event_task(waiter.task, WakeKind::Ticks);
        break;
      case EventWaitKind::SpawnWhen:
      case EventWaitKind::SpawnAfter:
        _wake_event_task(waiter.task, WakeKind::Spawn);
        break;
      case EventWaitKind::CancelWhen:
      case EventWaitKind::CancelAfter:
        cancel_task(waiter.task);
        break;
    }
  }
}

void TaskScheduler::cancel_task(TaskHandle handle) {
  auto& task = task_at(handle);
  if (task.status == TaskStatus::Dead) {
    return;
  }

  const bool active =
    std::find(_active_tasks.begin(), _active_tasks.end(), handle) != _active_tasks.end();
  if (active) {
    task.pending_cancel = true;
  } else {
    _finish_task(handle, true);
  }
}

void TaskScheduler::cancel_bound_tasks(const EntityHandle& entity) {
  Vec<TaskHandle> cancel;
  for (size_t i = 0; i < _tasks.size(); ++i) {
    const auto& task = _tasks[i];
    if (task.status != TaskStatus::Dead && task.bound_entity && *task.bound_entity == entity) {
      cancel.push_back(static_cast<TaskHandle>(i));
    }
  }
  for (const auto handle : cancel) {
    cancel_task(handle);
  }
}

void TaskScheduler::clear() {
  static constexpr u32 PASS_COUNT = 64;
  for (u32 pass = 0; pass < PASS_COUNT; ++pass) {
    bool any_alive = false;
    for (size_t i = 0; i < _tasks.size(); ++i) {
      if (is_task_alive(static_cast<TaskHandle>(i))) {
        any_alive = true;
        cancel_task(static_cast<TaskHandle>(i));
      }
    }
    if (!any_alive) {
      break;
    }
  }

  while (!_ready_tasks.empty()) {
    _ready_tasks.pop();
  }
  _active_tasks.clear();
  _current_task.reset();
  _tasks.clear();
  _events.clear();
  _ticks = 0;
}

void TaskScheduler::tick() {
  ++_ticks;

  for (size_t i = 0; i < _tasks.size(); ++i) {
    auto& task = _tasks[i];
    if (task.status != TaskStatus::Suspended || task.in_ready) {
      continue;
    }

    switch (task.wait_kind) {
      case WaitKind::Delay:
        if (_ticks >= task.deadline) {
          task.wait_kind = WaitKind::None;
          task.wake_kind = WakeKind::Ticks;
          _enqueue_ready(static_cast<TaskHandle>(i));
        }
        break;
      case WaitKind::Event:
        if (task.has_timeout && _ticks >= task.deadline) {
          if (task.wait_event) {
            auto& event = event_at(*task.wait_event);
            std::erase_if(event.waiters, [&](const TaskWaiter& waiter) {
              return waiter.task == static_cast<TaskHandle>(i);
            });
          }
          task.wait_kind = WaitKind::None;
          task.wait_event.reset();
          task.has_timeout = false;
          task.wake_kind = WakeKind::Timeout;
          _enqueue_ready(static_cast<TaskHandle>(i));
        }
        break;
      case WaitKind::Subtasks:
        if (!check_alive_subtasks(static_cast<TaskHandle>(i))) {
          task.wait_kind = WaitKind::None;
          task.wake_kind = WakeKind::Ticks;
          _enqueue_ready(static_cast<TaskHandle>(i));
        }
        break;
      case WaitKind::None:
      case WaitKind::Stalled:
        break;
    }
  }

  while (!_ready_tasks.empty()) {
    const auto handle = _ready_tasks.top();
    _ready_tasks.pop();

    auto& task = task_at(handle);
    task.in_ready = false;
    if (task.status == TaskStatus::Dead) {
      continue;
    }

    if (!task.started) {
      _start_task(handle);
    } else {
      _resume_task(handle);
    }
  }
}

TaskManager::TaskManager() : _scheduler() {}

sol::state_view TaskManager::lua() const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->lua();
}

EventHandle TaskManager::create_event() {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->create_event();
}

void TaskManager::signal_event(EventHandle handle, const sol::variadic_args& args) {
  signal_event(handle, copy_args(args));
}

void TaskManager::signal_event(EventHandle handle) {
  signal_event(handle, sol::variadic_results{});
}

void TaskManager::signal_event(EventHandle handle, const sol::variadic_results& args) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->signal_event(handle, args);
}

bool TaskManager::signal_event_once(EventHandle handle, const sol::variadic_args& args) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  const auto& event = _scheduler->event_at(handle);
  if (event.canceled || event.signal_count != 0) {
    return false;
  }
  _scheduler->signal_event(handle, copy_args(args));
  return true;
}

void TaskManager::cancel_event(EventHandle handle) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->cancel_event(handle);
}

bool TaskManager::event_signaled(EventHandle handle) const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  const auto& event = _scheduler->event_at(handle);
  return !event.canceled && event.signal_count > 0;
}

bool TaskManager::event_canceled(EventHandle handle) const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->event_at(handle).canceled;
}

u32 TaskManager::event_signal_count(EventHandle handle) const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->event_at(handle).signal_count;
}

sol::variadic_results TaskManager::event_payload(EventHandle handle) const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->event_at(handle).payload;
}

TaskHandle TaskManager::spawn_immediate(const sol::protected_function& func,
                                        const sol::variadic_args& args, NullTaskHandle parent) {
  return spawn_immediate(func, copy_args(args), parent);
}

TaskHandle TaskManager::spawn_immediate(const sol::protected_function& func,
                                        const sol::variadic_results& args, NullTaskHandle parent) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->spawn_immediate(func, args, parent);
}

TaskHandle TaskManager::spawn_delayed(const sol::protected_function& func,
                                      const sol::variadic_args& args, u64 delay_ticks,
                                      NullTaskHandle parent) {
  return spawn_delayed(func, copy_args(args), delay_ticks, parent);
}

TaskHandle TaskManager::spawn_delayed(const sol::protected_function& func,
                                      const sol::variadic_results& args, u64 delay_ticks,
                                      NullTaskHandle parent) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->spawn_delayed(func, args, parent, delay_ticks);
}

TaskHandle TaskManager::spawn_on_event(const sol::protected_function& func,
                                       const sol::variadic_args& args, EventHandle event,
                                       EventWaitKind kind, NullTaskHandle parent) {
  return spawn_on_event(func, copy_args(args), event, kind, parent);
}

TaskHandle TaskManager::spawn_on_event(const sol::protected_function& func,
                                       const sol::variadic_results& args, EventHandle event,
                                       EventWaitKind kind, NullTaskHandle parent) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->spawn_on_event(func, args, event, kind, parent);
}

bool TaskManager::task_alive(TaskHandle handle) const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->is_task_alive(handle);
}

TaskStatus TaskManager::task_status(TaskHandle handle) const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->task_at(handle).status;
}

std::string_view TaskManager::task_name(TaskHandle handle) const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->task_at(handle).name;
}

void TaskManager::set_task_name(TaskHandle handle, std::string_view name) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  auto& task = _scheduler->task_at(handle);
  kawa_assert(task.status != TaskStatus::Dead);
  task.name.assign(name);
}

EventHandle TaskManager::task_finished_event(TaskHandle handle) const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->task_at(handle).finished_event;
}

void TaskManager::cancel_task(TaskHandle handle) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->cancel_task(handle);
}

void TaskManager::add_defer(TaskHandle handle, const sol::protected_function& func) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  auto& task = _scheduler->task_at(handle);
  kawa_assert(task.status != TaskStatus::Dead);
  task.defers.push_back(func);
}

void TaskManager::bind_entity(TaskHandle handle, const EntityHandle& entity) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  auto& task = _scheduler->task_at(handle);
  if (task.status == TaskStatus::Dead) {
    return;
  }
  task.bound_entity = entity;
}

void TaskManager::cancel_bound_tasks(const EntityHandle& entity) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->cancel_bound_tasks(entity);
}

NullTaskHandle TaskManager::current_task() const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->current_task();
}

void TaskManager::set_delay_wait(TaskHandle handle, u64 ticks) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->set_delay_wait(handle, ticks);
}

void TaskManager::set_event_wait(TaskHandle handle, EventHandle event, EventWaitKind kind,
                                 Optional<u32> timeout_ticks) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->set_event_wait(handle, event, kind, timeout_ticks);
}

void TaskManager::set_subtasks_wait(TaskHandle handle) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->set_subtasks_wait(handle);
}

void TaskManager::set_stall_wait(TaskHandle handle) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->set_stall_wait(handle);
}

bool TaskManager::has_live_subtasks(TaskHandle handle) const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->check_alive_subtasks(handle);
}

void TaskManager::subscribe_cancel(EventHandle event, TaskHandle target, bool after_cancel) {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->subscribe_cancel(event, target, after_cancel);
}

void TaskManager::tick() {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->tick();
}

void TaskManager::clear() {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  _scheduler->clear();
}

u64 TaskManager::tick_count() const {
  kawa_assert(_scheduler, "TaskManager uninitialized");
  return _scheduler->tick_count();
}

} // namespace kawa
