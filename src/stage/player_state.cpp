#include "stage/player_state.hpp"

#include "model/registry.hpp"

namespace kawa {

PlayerState::PlayerState() = default;

void PlayerState::init(TaskManager& tasks, const PlayerType& type, PlayerShotId shot,
                       const Vec2f32& pos) {
  reset();
  {
    const auto shoot = tasks.create_event();
    const auto bomb_used = tasks.create_event();
    const auto hit = tasks.create_event();
    const auto death = tasks.create_event();
    const auto respawn = tasks.create_event();
    const auto focus_changed = tasks.create_event();
    const auto power_changed = tasks.create_event();
    const auto graze = tasks.create_event();
    const auto item_collected = tasks.create_event();
    _events.emplace(shoot, bomb_used, hit, death, respawn, focus_changed, power_changed, graze,
                    item_collected);
  }
  _type = type.id();
  kawa_assert((size_t)shot < type.shots().size()); // delegate this to the stage
  _shot = shot;
  stats = type.shots()[shot].stats_override.value_or(type.stats);
  deathbomb_window = stats.deathbomb_ticks;
  bomb_duration = type.shots()[shot].bomb_duration;
  this->pos = pos;
}

void PlayerState::reset() {
  _type.reset();
  _shot.reset();
  _events.reset(); // we assume the task manager was also reset
  stats = {};
  shot_task.reset();
  bomb_task.reset();
  controller_task.reset();
  pos = {};
  vel = {};
  focus_delta = 0.f;
  is_focused = false;
  is_shooting = false;
  alive = true;
  lives = 3;
  bombs = 3;
  power = 0.f;
  score = 0;
  graze = 0;
  invuln_ticks = 0;
  deathbomb_ticks = 0;
  deathbomb_window = 8;
  bomb_duration = 180;
}

const PlayerType& PlayerState::type() const {
  kawa_assert(_type.has_value(), "Player not initialized");
  return EntityRegistry::get_player(*_type);
}

const PlayerType::ShotType& PlayerState::shot() const {
  kawa_assert(_shot.has_value(), "Player not initialized");
  return type().shots()[*_shot];
}

const PlayerState::PlayerEvents& PlayerState::events() const {
  kawa_assert(_events.has_value(), "Player not initialized");
  return *_events;
}

} // namespace kawa
