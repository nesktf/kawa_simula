#pragma once

#include "macro.h"

#include <ntf/optional.hpp>

namespace kawa {

using ntf::nullopt;
using ntf::nullopt_t;
using ntf::Optional;

template<typename T, T NullVal>
class NullInt {
public:
  constexpr NullInt() noexcept : _val(NullVal) {}

  constexpr NullInt(nullopt_t) noexcept : _val(NullVal) {}

  constexpr NullInt(T val) noexcept : _val(val) {}

public:
  constexpr ~NullInt() = default;
  constexpr NullInt(const NullInt&) = default;
  constexpr NullInt(NullInt&&) = default;
  constexpr NullInt& operator=(const NullInt&) = default;
  constexpr NullInt& operator=(NullInt&&) = default;

public:
  constexpr NullInt& operator=(nullopt_t) noexcept {
    _val = NullVal;
    return *this;
  }

  template<typename U = T>
  requires(!std::is_same_v<std::remove_cvref_t<U>, NullInt>)
  NullInt& operator=(U&& val) noexcept {
    _val = val;
    return *this;
  }

  friend constexpr bool operator==(const NullInt& lhs, const NullInt& rhs) noexcept {
    return lhs._val == rhs._val;
  }

  friend constexpr bool operator==(const NullInt& lhs, T rhs) noexcept { return lhs._val == rhs; }

  friend constexpr bool operator==(T lhs, const NullInt& rhs) noexcept { return lhs == rhs._val; }

public:
  constexpr void reset(T val = NullVal) { _val = val; }

  constexpr bool has_value() const noexcept { return _val != NullVal; }

  constexpr explicit operator bool() const noexcept { return has_value(); }

  template<typename U>
  constexpr T value_or(U&& def) && {
    return has_value() ? std::move(_val) : static_cast<T>(std::forward<U>(def));
  }

  template<typename U>
  constexpr T value_or(U&& def) const& {
    return has_value() ? _val : static_cast<T>(std::forward<U>(def));
  }

  constexpr T&& value() && {
#ifdef __cpp_exceptions
    if (_val == NullVal) {
      throw ntf::BadOptionalAccess();
    }
#else
    kawa_assert(_val != NullVal, "Empty NullInt");
#endif
    return std::move(_val);
  }

  constexpr T&& value() const&& {
#ifdef __cpp_exceptions
    if (_val == NullVal) {
      throw ntf::BadOptionalAccess();
    }
#else
    kawa_assert(_val != NullVal, "Empty NullInt");
#endif
    return std::move(_val);
  }

  constexpr T& value() & {
#ifdef __cpp_exceptions
    if (_val == NullVal) {
      throw ntf::BadOptionalAccess();
    }
#else
    kawa_assert(_val != NullVal, "Empty NullInt");
#endif
    return _val;
  }

  constexpr const T& value() const& {
#ifdef __cpp_exceptions
    if (_val == NullVal) {
      throw ntf::BadOptionalAccess();
    }
#else
    kawa_assert(_val != NullVal, "Empty NullInt");
#endif
    return _val;
  }

  constexpr T& operator*() {
    kawa_assert(_val != NullVal, "Empty NullInt");
    return _val;
  }

  constexpr const T& operator*() const {
    kawa_assert(_val != NullVal, "Empty NullInt");
    return _val;
  }

private:
  T _val;
};

} // namespace kawa
