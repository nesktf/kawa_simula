#include <catch2/catch_test_macros.hpp>

#include "package/lang_store.hpp"
#include "package/save_store.hpp"
#include "script/context_impl.hpp"
#include "stage/stage.hpp"

#include <sol/sol.hpp>

#include <string>

using namespace kawa;

namespace {

class TaskFixture {
public:
  TaskFixture() : _lang(), _saves(), _script(), _errored() {
    const u32 loaded = _script.init(_lang, _saves, {}, _errored);
    REQUIRE(loaded == 0);
  }

public:
  sol::state_view lua() { return _script.lua(); }

  TaskManager& tasks() { return _script.tasks(); }

  void run(std::string_view code) { lua().script(code); }

  void update(u32 ticks = 1) {
    for (u32 i = 0; i < ticks; ++i) {
      _script.tasks().tick();
    }
  }

private:
  LangStore _lang;
  SaveStore _saves;
  ScriptContext _script;
  Vec<ModId> _errored;
};

bool is_nil(sol::state_view lua, const char* name) {
  sol::object value = lua[name];
  return !value.valid() || value.get_type() == sol::type::nil;
}

} // namespace

TEST_CASE("spawn_task starts synchronously", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    order = {}
    kawa.spawn_task(function()
      order[#order + 1] = "task"
    end)
    order[#order + 1] = "script"
  )");

  sol::table order = fixture.lua()["order"];
  REQUIRE(order.size() == 2);
  CHECK(order[1].get<std::string>() == "task");
  CHECK(order[2].get<std::string>() == "script");
}

TEST_CASE("spawn_task forwards arguments into the coroutine", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    got = nil
    kawa.spawn_task(function(a, b, c)
      got = { a = a, b = b, c = c }
    end, "hello", 42, true)
  )");

  sol::table got = fixture.lua()["got"];
  REQUIRE(got.valid());
  CHECK(got["a"].get<std::string>() == "hello");
  CHECK(got["b"].get<i32>() == 42);
  CHECK(got["c"].get<bool>());
}

TEST_CASE("task_wait resumes after the requested number of ticks", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    waited = nil
    kawa.spawn_task(function()
      waited = kawa.task_wait(3)
    end)
  )");

  CHECK(is_nil(fixture.lua(), "waited"));
  fixture.update(2);
  CHECK(is_nil(fixture.lua(), "waited"));
  fixture.update();
  CHECK(fixture.lua()["waited"].get<i32>() == 3);
}

TEST_CASE("task_current, task_yield, task_wait_secs, and task_defer aliases", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    current_ok = false
    yield_waited = nil
    secs_waited = nil
    defer_ok = false

    task = kawa.spawn_task(function()
      local current = kawa.task_current()
      current_ok = current ~= nil and current:status() == "running"
      kawa.task_defer(function(canceled)
        defer_ok = not canceled
      end)
      yield_waited = kawa.task_yield()
      secs_waited = kawa.task_wait_secs(0)
    end)
  )");

  CHECK(fixture.lua()["current_ok"].get<bool>());
  fixture.update(1);
  CHECK(fixture.lua()["yield_waited"].get<i32>() == 1);
  CHECK(is_nil(fixture.lua(), "secs_waited"));

  fixture.update(1);
  CHECK(fixture.lua()["secs_waited"].get<i32>() == 1);
  CHECK(fixture.lua()["defer_ok"].get<bool>());
  CHECK_FALSE(fixture.lua()["task"].get<LuaTask>().is_alive());
}

TEST_CASE("task_wait_for returns event payload and waited ticks", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    got = nil
    kawa.spawn_task(function()
      local status, ticks, a, b = kawa.task_wait_for(ev)
      got = { status = status, ticks = ticks, a = a, b = b }
    end)
    ev:signal("hello", 42)
  )");

  CHECK(is_nil(fixture.lua(), "got"));
  fixture.update();

  sol::table got = fixture.lua()["got"];
  REQUIRE(got.valid());
  CHECK(got["status"].get<std::string>() == "signaled");
  CHECK(got["ticks"].get<i32>() == 1);
  CHECK(got["a"].get<std::string>() == "hello");
  CHECK(got["b"].get<i32>() == 42);
}

TEST_CASE("task_wait_once returns an already signaled event immediately", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    ev:signal("cached", 7)
    got = nil
    kawa.spawn_task(function()
      local status, ticks, a, b = kawa.task_wait_once(ev)
      got = { status = status, ticks = ticks, a = a, b = b }
    end)
  )");

  sol::table got = fixture.lua()["got"];
  REQUIRE(got.valid());
  CHECK(got["status"].get<std::string>() == "signaled");
  CHECK(got["ticks"].get<i32>() == 0);
  CHECK(got["a"].get<std::string>() == "cached");
  CHECK(got["b"].get<i32>() == 7);
}

TEST_CASE("task_wait_for waits for a signal newer than the cached one", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    ev:signal("old")
    got = nil
    kawa.spawn_task(function()
      local status, ticks, value = kawa.task_wait_for(ev)
      got = { status = status, ticks = ticks, value = value }
    end)
  )");

  fixture.update();
  CHECK(is_nil(fixture.lua(), "got"));

  fixture.run("ev:signal('new')");
  fixture.update();

  sol::table got = fixture.lua()["got"];
  REQUIRE(got.valid());
  CHECK(got["status"].get<std::string>() == "signaled");
  CHECK(got["ticks"].get<i32>() == 2);
  CHECK(got["value"].get<std::string>() == "new");
}

TEST_CASE("task_wait_for times out after the requested ticks", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    got = nil
    kawa.spawn_task(function()
      local status, ticks = kawa.task_wait_for(ev, 2)
      got = { status = status, ticks = ticks }
    end)
  )");

  fixture.update(1);
  CHECK(is_nil(fixture.lua(), "got"));
  fixture.update(1);

  sol::table got = fixture.lua()["got"];
  REQUIRE(got.valid());
  CHECK(got["status"].get<std::string>() == "timeout");
  CHECK(got["ticks"].get<i32>() == 2);
}

TEST_CASE("cancelled events wake task_wait_for with canceled status", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    got = nil
    kawa.spawn_task(function()
      local status, ticks = kawa.task_wait_for(ev)
      got = { status = status, ticks = ticks }
    end)
    ev:cancel()
  )");

  fixture.update();

  sol::table got = fixture.lua()["got"];
  REQUIRE(got.valid());
  CHECK(got["status"].get<std::string>() == "canceled");
  CHECK(got["ticks"].get<i32>() == 1);
}

TEST_CASE("event cancel cancels wait_or_die and runs defers LIFO", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    order = {}
    task = kawa.spawn_task(function()
      kawa.task_defer(function(canceled)
        order[#order + 1] = "first:" .. tostring(canceled)
      end)
      kawa.task_defer(function(canceled)
        order[#order + 1] = "second:" .. tostring(canceled)
      end)
      kawa.task_wait_or_die(ev)
      order[#order + 1] = "resumed"
    end)
    ev:cancel()
  )");

  sol::table order = fixture.lua()["order"];
  REQUIRE(order.size() == 2);
  CHECK(order[1].get<std::string>() == "second:true");
  CHECK(order[2].get<std::string>() == "first:true");

  LuaTask task = fixture.lua()["task"];
  CHECK_FALSE(task.is_alive());
  CHECK(std::string(task.status()) == "dead");
  CHECK(task.events().valid());
}

TEST_CASE("task_wait_or_die on an already cancelled event aborts the task", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    ev:cancel()
    defer_canceled = nil
    after_wait = false
    task = kawa.spawn_task(function()
      kawa.task_defer(function(canceled)
        defer_canceled = canceled
      end)
      kawa.task_wait_or_die(ev)
      after_wait = true
    end)
  )");

  CHECK(fixture.lua()["defer_canceled"].get<bool>());
  CHECK_FALSE(fixture.lua()["after_wait"].get<bool>());
  CHECK_FALSE(fixture.lua()["task"].get<LuaTask>().is_alive());
}

TEST_CASE("normal task exit runs defers LIFO with canceled=false", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    order = {}
    task = kawa.spawn_task(function()
      kawa.task_defer(function(canceled) order[#order + 1] = "a:" .. tostring(canceled) end)
      kawa.task_defer(function(canceled) order[#order + 1] = "b:" .. tostring(canceled) end)
    end)
  )");

  sol::table order = fixture.lua()["order"];
  REQUIRE(order.size() == 2);
  CHECK(order[1].get<std::string>() == "b:false");
  CHECK(order[2].get<std::string>() == "a:false");

  LuaTask task = fixture.lua()["task"];
  CHECK_FALSE(task.is_alive());

  sol::object events = task.events();
  REQUIRE(events.is<sol::table>());
  sol::table event_table = events.as<sol::table>();
  LuaEvent finished = event_table["finished"];
  CHECK(finished.is_signaled());
}

TEST_CASE("Task:defer registers callbacks on a specific task", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    method_defer = nil
    task = kawa.spawn_task(function()
      kawa.task_wait(1)
    end)
    task:defer(function(canceled)
      method_defer = canceled
    end)
  )");

  CHECK(is_nil(fixture.lua(), "method_defer"));
  fixture.update();
  CHECK_FALSE(fixture.lua()["method_defer"].get<bool>());
}

TEST_CASE("task errors cancel the task and run defers as canceled", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    defer_canceled = nil
    error_task = kawa.spawn_task(function()
      kawa.task_defer(function(canceled)
        defer_canceled = canceled
      end)
      error("boom")
    end)
    error_alive = error_task:is_alive()
    error_finished = error_task.events.finished:is_signaled()
  )");

  CHECK(fixture.lua()["defer_canceled"].get<bool>());
  CHECK_FALSE(fixture.lua()["error_alive"].get<bool>());
  CHECK_FALSE(fixture.lua()["error_finished"].get<bool>());
}

TEST_CASE("task_wait_subtasks waits for all children", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    order = {}
    kawa.spawn_task(function()
      kawa.spawn_subtask(function()
        kawa.task_wait(2)
        order[#order + 1] = "child"
      end)
      local waited = kawa.task_wait_subtasks()
      order[#order + 1] = "parent:" .. tostring(waited)
    end)
  )");

  fixture.update(1);
  CHECK(fixture.lua()["order"].get<sol::table>().size() == 0);
  fixture.update(1);

  sol::table order = fixture.lua()["order"];
  REQUIRE(order.size() == 2);
  CHECK(order[1].get<std::string>() == "child");
  CHECK(order[2].get<std::string>() == "parent:2");
}

TEST_CASE("task_wait_other waits for another task to finish", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    child_done = false
    waited = nil
    other_done = false

    child = kawa.spawn_task(function()
      kawa.task_wait(2)
      child_done = true
    end)

    kawa.spawn_task(function()
      waited = kawa.task_wait_other(child)
      other_done = true
    end)
  )");

  fixture.update(1);
  CHECK_FALSE(fixture.lua()["child_done"].get<bool>());
  CHECK_FALSE(fixture.lua()["other_done"].get<bool>());

  fixture.update(1);
  CHECK(fixture.lua()["child_done"].get<bool>());
  CHECK(fixture.lua()["other_done"].get<bool>());
  CHECK(fixture.lua()["waited"].get<i32>() == 2);
}

TEST_CASE("task_stall only ends through cancellation", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    order = {}
    task = kawa.spawn_task(function()
      kawa.task_defer(function(canceled) order[#order + 1] = "defer:" .. tostring(canceled) end)
      kawa.task_stall()
      order[#order + 1] = "resumed"
    end)
  )");

  LuaTask task = fixture.lua()["task"];
  CHECK(task.is_alive());
  CHECK(std::string(task.status()) == "suspended");

  task.cancel();
  CHECK_FALSE(task.is_alive());

  sol::table order = fixture.lua()["order"];
  REQUIRE(order.size() == 1);
  CHECK(order[1].get<std::string>() == "defer:true");
}

TEST_CASE("delayed tasks start on the requested tick", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    order = {}
    negative = kawa.spawn_delayed_task(-1, function() order[#order + 1] = "negative" end)
    kawa.spawn_delayed_task(0, function() order[#order + 1] = "zero" end)
    kawa.spawn_delayed_task(2, function() order[#order + 1] = "two" end)
    order[#order + 1] = "script"
  )");

  CHECK(is_nil(fixture.lua(), "negative"));

  sol::table order = fixture.lua()["order"];
  REQUIRE(order.size() == 1);
  CHECK(order[1].get<std::string>() == "script");

  fixture.update(1);
  REQUIRE(order.size() == 2);
  CHECK(order[2].get<std::string>() == "zero");

  fixture.update(1);
  REQUIRE(order.size() == 3);
  CHECK(order[3].get<std::string>() == "two");
}

TEST_CASE("spawn_task_when and spawn_task_after react to signals and cancels", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    order = {}
    kawa.spawn_task_when(ev, function() order[#order + 1] = "when" end)
    kawa.spawn_task_after(ev, function() order[#order + 1] = "after" end)
  )");

  sol::table order = fixture.lua()["order"];
  CHECK(order.size() == 0);
  fixture.update();
  CHECK(order.size() == 0);

  fixture.run("ev:signal()");
  fixture.update();
  REQUIRE(order.size() == 2);
  CHECK(order[1].get<std::string>() == "when");
  CHECK(order[2].get<std::string>() == "after");

  fixture.run(R"(
    already = kawa.create_event()
    already:signal()
    immediate = {}
    kawa.spawn_task_when(already, function() immediate[#immediate + 1] = "ran" end)
  )");
  sol::table immediate = fixture.lua()["immediate"];
  REQUIRE(immediate.size() == 1);
  CHECK(immediate[1].get<std::string>() == "ran");

  fixture.run(R"(
    canceled = kawa.create_event()
    canceled:cancel()
    canceled_order = {}
    when_task = kawa.spawn_task_when(canceled, function()
      canceled_order[#canceled_order + 1] = "when"
    end)
    after_task = kawa.spawn_task_after(canceled, function()
      canceled_order[#canceled_order + 1] = "after"
    end)
  )");

  sol::table canceled_order = fixture.lua()["canceled_order"];
  REQUIRE(canceled_order.size() == 1);
  CHECK(canceled_order[1].get<std::string>() == "after");

  LuaTask when_task = fixture.lua()["when_task"];
  LuaTask after_task = fixture.lua()["after_task"];
  CHECK_FALSE(when_task.is_alive());
  CHECK_FALSE(after_task.is_alive());
}

TEST_CASE("cancel_task_when and cancel_task_after subscribe to events", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev_when = kawa.create_event()
    ev_after = kawa.create_event()
    when_order = {}
    after_order = {}

    when_task = kawa.spawn_task(function()
      kawa.task_defer(function(canceled)
        when_order[#when_order + 1] = tostring(canceled)
      end)
      kawa.task_stall()
    end)
    after_task = kawa.spawn_task(function()
      kawa.task_defer(function(canceled)
        after_order[#after_order + 1] = tostring(canceled)
      end)
      kawa.task_stall()
    end)

    kawa.cancel_task_when(ev_when, when_task)
    kawa.cancel_task_after(ev_after, after_task)
  )");

  fixture.run("ev_when:signal()");
  fixture.run("ev_after:cancel()");

  LuaTask when_task = fixture.lua()["when_task"];
  LuaTask after_task = fixture.lua()["after_task"];
  CHECK_FALSE(when_task.is_alive());
  CHECK_FALSE(after_task.is_alive());

  sol::table when_order = fixture.lua()["when_order"];
  sol::table after_order = fixture.lua()["after_order"];
  REQUIRE(when_order.size() == 1);
  REQUIRE(after_order.size() == 1);
  CHECK(when_order[1].get<std::string>() == "true");
  CHECK(after_order[1].get<std::string>() == "true");
}

TEST_CASE("finished tasks remain queryable through their wrapper", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    task = kawa.spawn_task(function() end)
    alive = task:is_alive()
    status = task:status()
    finished = task.events.finished:is_signaled()
    waited = nil
    kawa.spawn_task(function()
      waited = kawa.task_wait_other(task)
    end)
  )");

  CHECK_FALSE(fixture.lua()["alive"].get<bool>());
  CHECK(fixture.lua()["status"].get<std::string>() == "dead");
  CHECK(fixture.lua()["finished"].get<bool>());
  CHECK(fixture.lua()["waited"].get<i32>() == 0);
}

TEST_CASE("task names are readable while dead", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    task = kawa.spawn_task(function()
      kawa.task_wait(1)
    end)
    task.name = "worker"
    name_before = task.name
  )");

  CHECK(fixture.lua()["name_before"].get<std::string>() == "worker");

  fixture.update();
  CHECK_FALSE(fixture.lua()["task"].get<LuaTask>().is_alive());
  CHECK(fixture.lua()["task"].get<LuaTask>().name().valid());
}

TEST_CASE("signal_once only signals an un-signaled event", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    ev:signal_once("first")
    ev:signal_once("second")
    count = ev.signal_count
    signaled = ev:is_signaled()
    got = nil
    kawa.spawn_task(function()
      local status, ticks, value = kawa.task_wait_once(ev)
      got = { status = status, ticks = ticks, value = value }
    end)
  )");

  CHECK(fixture.lua()["count"].get<u32>() == 1);
  CHECK(fixture.lua()["signaled"].get<bool>());

  sol::table got = fixture.lua()["got"];
  REQUIRE(got.valid());
  CHECK(got["status"].get<std::string>() == "signaled");
  CHECK(got["ticks"].get<i32>() == 0);
  CHECK(got["value"].get<std::string>() == "first");
}

TEST_CASE("event payloads preserve nil arguments", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    ev:signal(nil, 5)
    got = nil
    kawa.spawn_task(function()
      local status, ticks, first, second = kawa.task_wait_once(ev)
      got = { status = status, ticks = ticks, first = first, second = second }
    end)
  )");

  sol::table got = fixture.lua()["got"];
  REQUIRE(got.valid());
  CHECK(got["status"].get<std::string>() == "signaled");
  CHECK(got["ticks"].get<i32>() == 0);
  CHECK_FALSE(got["first"].valid());
  CHECK(got["second"].get<i32>() == 5);
}

TEST_CASE("parents cancel live children when they finish", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    order = {}
    kawa.spawn_task(function()
      kawa.spawn_subtask(function()
        kawa.task_defer(function(canceled)
          order[#order + 1] = "child:" .. tostring(canceled)
        end)
        kawa.task_stall()
      end)
    end)
  )");

  sol::table order = fixture.lua()["order"];
  REQUIRE(order.size() == 1);
  CHECK(order[1].get<std::string>() == "child:true");
}

TEST_CASE("defers may create events and spawn tasks", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    order = {}
    kawa.spawn_task(function()
      kawa.task_defer(function()
        for i = 1, 128 do
          kawa.create_event()
        end
        kawa.spawn_task(function()
          order[#order + 1] = "spawned"
        end)
      end)
    end)
  )");

  sol::table order = fixture.lua()["order"];
  REQUIRE(order.size() == 1);
  CHECK(order[1].get<std::string>() == "spawned");
}

TEST_CASE("event wakeups survive reentrant event creation", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    ev = kawa.create_event()
    got = nil

    victim = kawa.spawn_task(function()
      kawa.task_defer(function()
        for i = 1, 128 do
          kawa.create_event()
        end
      end)
      kawa.task_stall()
    end)

    kawa.cancel_task_when(ev, victim)

    kawa.spawn_task(function()
      local status, ticks, value = kawa.task_wait_for(ev)
      got = { status = status, ticks = ticks, value = value }
    end)

    ev:signal("payload")
  )");

  fixture.update();

  sol::table got = fixture.lua()["got"];
  REQUIRE(got.valid());
  CHECK(got["status"].get<std::string>() == "signaled");
  CHECK(got["ticks"].get<i32>() == 1);
  CHECK(got["value"].get<std::string>() == "payload");

  LuaTask victim = fixture.lua()["victim"];
  CHECK_FALSE(victim.is_alive());
}

TEST_CASE("bound tasks are cancelled when their entity is removed", "[stage/task]") {
  TaskFixture fixture;

  fixture.run(R"(
    task = kawa.spawn_task(function()
      kawa.task_stall()
    end)
  )");

  LuaTask task = fixture.lua()["task"];
  const TaskHandle handle = task.handle();
  const EntityHandle entity = make_entity_handle<EntityKind::Enemy>(pack_freelist_handle(7, 1));
  const EntityHandle other = make_entity_handle<EntityKind::Enemy>(pack_freelist_handle(8, 1));

  fixture.tasks().bind_entity(handle, entity);
  CHECK(fixture.tasks().task_alive(handle));

  fixture.tasks().cancel_bound_tasks(other);
  CHECK(fixture.tasks().task_alive(handle));

  fixture.tasks().cancel_bound_tasks(entity);
  CHECK_FALSE(fixture.tasks().task_alive(handle));
}
