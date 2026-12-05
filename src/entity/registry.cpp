#include "entity/registry.hpp"

#include "entity/player_entity.hpp"
#include "util/sparse.hpp"

#include <unordered_map>

namespace kawa {

namespace {

template<typename T>
using KeyMap = std::unordered_map<NamespacedKey, T, NamespacedKey::Hash>;

struct Self {
  SparseSet<PlayerType> players{EntityRegistry::MAX_PLAYER_ENTRIES};
  KeyMap<PlayerId> key_to_player;
} self;

} // namespace

void EntityRegistry::initialize() {
  destroy();
}

void EntityRegistry::destroy() {
  self.players.clear();
  self.key_to_player.clear();
}

auto EntityRegistry::register_player(const NamespacedKey& key) -> Expect<Ref<PlayerType>> {
  if (self.key_to_player.find(key) != self.key_to_player.end()) {
    return {unexpect, Error::KeyExists};
  }
  auto pos = self.players.find_spot();
  if (!pos) {
    return {unexpect, Error::RegistryFull};
  }
  auto& ref = self.players.emplace(*pos, PlayerType::create_t(), (PlayerId)*pos, key);
  self.key_to_player.emplace(key, (PlayerId)*pos);
  return {in_place, ref};
}

NullPlayerId EntityRegistry::find_player_id(const NamespacedKey& key) {
  const auto it = self.key_to_player.find(key);
  return it == self.key_to_player.end() ? PLAYER_ID_NONE : it->second;
}

const PlayerType& EntityRegistry::get_player(PlayerId id) {
  kawa_assert(id != PLAYER_ID_NONE && self.players.has_entry(id));
  return self.players[id];
}

PlayerType& EntityRegistry::get_player_mut(PlayerId id) {
  kawa_assert(id != PLAYER_ID_NONE && self.players.has_entry(id));
  return self.players[id];
}

} // namespace kawa
