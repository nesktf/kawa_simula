#pragma once

#include "entity/player_entity.hpp"

namespace kawa {

class EntityRegistry {
private:
  EntityRegistry() = default;

public:
  static constexpr size_t MAX_PLAYER_ENTRIES = 256;

  enum class Error {
    RegistryFull,
    KeyExists,
  };

  template<typename T>
  using Expect = Expected<T, Error>;

public:
  static void initialize();
  static void destroy();

public:
  static Expect<Ref<PlayerType>> register_player(const NamespacedKey& key);

public:
  static NullPlayerId find_player_id(const NamespacedKey& key);
  static const PlayerType& get_player(PlayerId id);
  static PlayerType& get_player_mut(PlayerId id);
};

} // namespace kawa
