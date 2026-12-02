#pragma once

#include "util/identifier.hpp"
#include "util/optional.hpp"

#include <sol/forward.hpp>

namespace kawa {

class EntityRegistry;

KAWA_SIZED_HANDLE(PlayerHooks, (5 * LUA_FUNC_SIZE), 8);

enum PlayerId : u16 {
  PLAYER_ID_NONE = 0xFFFF,
};

using NullPlayerId = NullInt<PlayerId, PLAYER_ID_NONE>;

class PlayerType {
private:
  struct create_t {};

  friend EntityRegistry;

public:
  enum PlayerFlags {
    FLAGS_NONE = 0x0000,
  };

public:
  PlayerType(create_t, PlayerId id, const NamespacedKey& name) noexcept;
  ~PlayerType() noexcept;
  PlayerType(PlayerType&& other) noexcept;
  PlayerType& operator=(PlayerType&& other) noexcept;
  KAWA_NO_COPY(PlayerType);

public:
  PlayerId id() const noexcept { return _id; }

  PlayerHooks& hooks() noexcept { return *_hooks; }

  const NamespacedKey& name() const noexcept { return _name; }

  void clear_flags() noexcept { flags = (u32)FLAGS_NONE; }

  PlayerType& set_flag(PlayerFlags flag, bool val = true) noexcept {
    if (val) {
      flags |= (u32)flag;
    } else {
      flags = flags & ~flag;
    }
    return *this;
  }

private:
  PlayerId _id;
  NamespacedKey _name;
  PlayerHooksBuff _hooks;

public:
  u8 health = 6;
  f32 speed_mult = 1.f;
  f32 focus_mult = .8f;
  u32 flags = (u32)FLAGS_NONE;
};

} // namespace kawa
