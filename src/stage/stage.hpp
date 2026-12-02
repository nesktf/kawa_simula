#pragma once

#include "stage/entity_manager.hpp"

namespace kawa {

class Stage {
public:
  Stage(PlayerId player_id);

public:
  void update();

private:
  PlayerEntity _player;
  EntityManager _entities;
};

} // namespace kawa
