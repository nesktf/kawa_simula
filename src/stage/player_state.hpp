#pragma once

#include "model/player_type.hpp"
#include "stage/entities.hpp"

namespace kawa {

class PlayerState {
public:
  struct PlayerEvents {
    EventHandle shoot;
    EventHandle bomb_used;
    EventHandle hit;
    EventHandle death;
    EventHandle respawn;
    EventHandle focus_changed;
    EventHandle power_changed;
    EventHandle graze;
    EventHandle item_collected;
  };

public:
  static PlayerState create(TaskManager& tasks);

public:
  PlayerState();

public:
  void init(TaskManager& tasks, const PlayerType& type, PlayerShotId shot, const Vec2f32& pos);
  void reset();

public:
  const PlayerType& type() const;
  const PlayerType::ShotType& shot() const;
  const PlayerEvents& events() const;

private:
  NullPlayerId _type;
  NullPlayerShotId _shot;
  Optional<PlayerEvents> _events;

public:
  PlayerStats stats{};
  NullTaskHandle shot_task{};
  NullTaskHandle bomb_task{};
  NullTaskHandle controller_task{};
  Vec2f32 pos{};
  Vec2f32 vel{};
  f32 focus_delta = 0.f;
  bool is_focused = false;
  bool is_shooting = false;
  bool is_bombing = false;
  bool alive = true;
  u32 lives = 3;
  u32 bombs = 3;
  f32 power = 0.f;
  u64 score = 0;
  u64 graze = 0;
  u32 invuln_ticks = 0;
  u32 deathbomb_ticks = 0;
  u32 deathbomb_window = 8;
  u32 bomb_duration = 180;
};

} // namespace kawa
