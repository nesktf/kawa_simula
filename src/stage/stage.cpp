#include "stage/stage.hpp"

namespace kawa {

Stage::Stage(PlayerId player_id) : _player(player_id), _entities() {}

void Stage::update() {
  _entities.update(_player);
}

} // namespace kawa
