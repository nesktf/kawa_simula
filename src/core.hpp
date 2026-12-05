#pragma once

#include "macro.h"

#include "util/optional.hpp"

#include <ntf/buffer.hpp>
#include <ntf/expected.hpp>
#include <ntf/unique.hpp>
#include <ntf/vec.hpp>

#include <ranmath/ran.hpp>

#include <array>
#include <cassert>
#include <span>
#include <string_view>
#include <vector>

#define KAWA_NON_NULL_ENUM_HANDLE(_typename, _null_name, _size_type, _null_value) \
  enum _typename : _size_type {                                                   \
    _null_name = static_cast<_size_type>(_null_value),                            \
  };                                                                              \
  using Null##_typename = NullInt<_typename, _null_name>

#define KAWA_ENUM_HANDLE(_typename, _default_name, _size_type, _null_value) \
  enum _typename : _size_type {                                             \
    _default_name = static_cast<_size_type>(_null_value),                   \
  }

namespace kawa {

using namespace ntf::numdefs;

using ran::Cmplxf32;
using ran::Vec2f32;

using ntf::Expected;
using ntf::in_place;
using ntf::unexpect;
using ntf::unexpected;

template<typename T>
using UnqArray = ntf::UniqueArray<T>;

using ntf::InlineVec;
using ntf::make_unique_array;
using ntf::uninitialized;

using ntf::TypeBuffer;

template<typename T>
using Vec = std::vector<T>;

template<typename T, size_t N>
using Array = std::array<T, N>;

using std::to_array;

template<typename T, size_t Extent = std::dynamic_extent>
using Span = std::span<T, Extent>;

template<typename T, typename Deleter = std::default_delete<T>>
using Unq = std::unique_ptr<T, Deleter>;

template<typename Fn>
class DeferFn {
public:
  template<typename Func>
  constexpr DeferFn(Func&& func) : _func(std::forward<Func>(func)), _engaged(true) {}

  constexpr ~DeferFn() noexcept { invoke(); }

  DeferFn(DeferFn&&) = delete;
  DeferFn(const DeferFn&) = delete;
  DeferFn& operator=(DeferFn&&) = delete;
  DeferFn& operator=(const DeferFn&) = delete;

public:
  constexpr void invoke() noexcept {
    if (_engaged) {
      _func();
    }
    _engaged = false;
  }

  constexpr void operator()() noexcept { invoke(); }

  constexpr void disengage() noexcept { _engaged = false; }

private:
  Fn _func;
  bool _engaged;
};

template<typename Fn>
DeferFn(Fn) -> DeferFn<Fn>;

template<typename... Fs>
struct OverloadFn : Fs... {
  using Fs::operator()...;
};

template<typename... Fs>
OverloadFn(Fs...) -> OverloadFn<Fs...>;

template<typename T>
class Ref {
public:
  Ref(T& obj) noexcept : _ptr(std::addressof(obj)) {}

public:
  T* get() const { return _ptr; }

public:
  T& operator*() const {
    kawa_assert(_ptr);
    return *_ptr;
  }

  T* operator->() const {
    kawa_assert(_ptr);
    return _ptr;
  }

  operator T&() const { return **this; }

private:
  T* _ptr;
};

template<typename T>
using NullRef = T*;

template<typename T>
using SvExpect = Expected<T, std::string_view>;

static constexpr u32 TICKRATE = 60;

enum class Difficulty : u8 {
  Easy = 0, // EEEHHH?! EASY MODO??!! KIMOOOOII
  Normal = 1,
  Hard = 2,
  Lunatic = 3,
  Extra = 4,
  Phantom = 5,
};

constexpr inline u8 DIFF_COUNT = 6;

enum DifficultyMask : u8 {
  DIFF_MASK_NONE = 0,
  DIFF_MASK_EASY = 1 << 0,
  DIFF_MASK_NORMAL = 1 << 1,
  DIFF_MASK_HARD = 1 << 2,
  DIFF_MASK_LUNATIC = 1 << 3,
  DIFF_MASK_EXTRA = 1 << 4,
  DIFF_MASK_PHANTOM = 1 << 5,
  DIFF_MASK_MAIN = DIFF_MASK_EASY | DIFF_MASK_NORMAL | DIFF_MASK_HARD | DIFF_MASK_LUNATIC,
};

// these need to be valid before being used
KAWA_NON_NULL_ENUM_HANDLE(PlayerId, PLAYER_ID_NONE, u32, -1);
KAWA_NON_NULL_ENUM_HANDLE(BossId, BOSS_ID_NONE, u32, -1);
KAWA_NON_NULL_ENUM_HANDLE(SpellcardId, SPELLCARD_ID_NONE, u32, -1);
KAWA_NON_NULL_ENUM_HANDLE(EnemyId, ENEMY_ID_NONE, u32, -1);
KAWA_NON_NULL_ENUM_HANDLE(ItemId, ITEM_ID_NONE, u32, -1);
KAWA_NON_NULL_ENUM_HANDLE(StageId, STAGE_ID_NONE, u32, -1);
KAWA_NON_NULL_ENUM_HANDLE(StoryId, STORY_ID_NONE, u32, -1);
KAWA_NON_NULL_ENUM_HANDLE(TextureId, TEXTURE_ID_NONE, u32,
                          0); // 0 to match opengl, this handle is just GLuint

// these have a default fallback
KAWA_ENUM_HANDLE(SpriteId, SPRITE_ID_DEFAULT, u32, 0);
KAWA_ENUM_HANDLE(AnimId, ANIM_ID_DEFAULT, u32, 0);
KAWA_ENUM_HANDLE(FontId, FONT_ID_DEFAULT, u32, 0);
KAWA_ENUM_HANDLE(BGMId, BGM_ID_DEFAULT, u32, 0);
KAWA_ENUM_HANDLE(SFXId, SFX_ID_DEFAULT, u32, 0);

class SpriteOrAnim {
private:
  struct create_t {};

public:
  static SpriteOrAnim of_sprite(SpriteId id) { return {create_t(), static_cast<u32>(id), false}; }

  static SpriteOrAnim of_anim(AnimId id) { return {create_t(), static_cast<u32>(id), true}; }

public:
  SpriteOrAnim() noexcept : _id((u32)SPRITE_ID_DEFAULT), _is_anim(false) {}

  SpriteOrAnim(create_t, u32 id, bool is_anim) noexcept : _id(id), _is_anim(is_anim) {}

public:
  bool is_anim() const noexcept { return _is_anim; }

  SpriteId as_sprite() const {
    kawa_assert(!_is_anim);
    return static_cast<SpriteId>(_id);
  }

  AnimId as_anim() const {
    kawa_assert(_is_anim);
    return static_cast<AnimId>(_id);
  }

private:
  u32 _id;
  bool _is_anim;
};

using NullSpriteOrAnim = Optional<SpriteOrAnim>;

struct Rect {
  f32 left = 0.f;
  f32 top = 0.f;
  f32 right = 0.f;
  f32 bottom = 0.f;
};

} // namespace kawa
