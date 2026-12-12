#include "stage/stage.hpp"

#include "stage/task_manager.hpp"

namespace kawa {

Stage::Stage(TaskManager& tasks, ScriptContext& script) : _tasks(tasks), _script(script) {}

void Stage::update() {
  _tasks->tick();
}

} // namespace kawa
