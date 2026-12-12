#pragma once

#include "core.hpp"

namespace kawa {

class TaskManager;
class ScriptContext;

class Stage {
public:
  Stage(TaskManager& manager, ScriptContext& script);

  KAWA_NO_COPY(Stage);
  KAWA_NO_MOVE(Stage);

public:
  void update();

private:
  Ref<TaskManager> _tasks;
  Ref<ScriptContext> _script;
};

} // namespace kawa
