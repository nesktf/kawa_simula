#include "entity/player_entity.hpp"

#include "script/player_api.hpp"

namespace kawa {

PlayerType::PlayerType(create_t, PlayerId id, const NamespacedKey& name) noexcept :
    _id(id), _name(name) {
  _hooks.construct();
}

PlayerType::~PlayerType() noexcept {
  _hooks.destroy();
}

PlayerType::PlayerType(PlayerType&& other) noexcept :
    _id(std::move(other._id)), _name(std::move(other._name)), health(other.health),
    speed_mult(other.speed_mult), focus_mult(other.focus_mult), flags(other.flags) {
  _hooks.construct(std::move(*other._hooks));
}

PlayerType& PlayerType::operator=(PlayerType&& other) noexcept {
  if (this != &other) {
    _hooks.destroy();
    _id = std::move(other._id);
    _name = std::move(other._name);
    _hooks.construct(std::move(*other._hooks));
    health = other.health;
    speed_mult = other.speed_mult;
    focus_mult = other.focus_mult;
    flags = other.flags;
  }
  return *this;
}

} // namespace kawa
