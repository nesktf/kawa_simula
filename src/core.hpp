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
    ntvb_assert(_ptr);
    return *_ptr;
  }

  T* operator->() const {
    ntvb_assert(_ptr);
    return _ptr;
  }

  operator T&() const { return **this; }

private:
  T* _ptr;
};

template<typename T>
using NullRef = T*;

constexpr auto missing_texture = []() {
  Array<u8, 4 * 16 * 16> pixels;
  for (u32 x = 0; x < 16; x++) {
    for (u32 y = 0; y < 16; y++) {
      const u8 a = 0xFF;
      const u8 g = 0x00;
      u8 r = 0x00;
      u8 b = 0x00;
      if ((x % 2) ^ (y % 2)) {
        // make magenta
        r = 0xFF;
        b = 0xFF;
      }
      pixels[(y * 16 + x) * 4 + 0] = r;
      pixels[(y * 16 + x) * 4 + 1] = g;
      pixels[(y * 16 + x) * 4 + 2] = b;
      pixels[(y * 16 + x) * 4 + 3] = a;
    }
  }
  return pixels;
}();

template<typename T>
using SvExpect = Expected<T, std::string_view>;

static constexpr size_t LUA_VIEW_SIZE = 40; // sizeof(sol::state_view)
static constexpr size_t LUA_FUNC_SIZE = 32; // sizeof(sol::protected_function)

enum PlayerId : u16 {
  PLAYER_ID_NONE = 0xFFFF,
};

using NullPlayerId = NullInt<PlayerId, PLAYER_ID_NONE>;

} // namespace kawa
