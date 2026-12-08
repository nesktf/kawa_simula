#pragma once

#include "core.hpp"

namespace kawa {

template<size_t MaxSize>
struct InlineString {
public:
  static constexpr size_t MAX_SIZE = MaxSize;

public:
  struct Hash {
    constexpr size_t operator()(const InlineString& str) const {
      return std::hash<std::string_view>{}(std::string_view{str._data, str._size});
    }
  };

  struct Equals {
    constexpr bool operator()(const InlineString& a, const InlineString& b) const {
      return a.as_view() == b.as_view();
    }
  };

public:
  constexpr static InlineString from_view(std::string_view src) {
    InlineString str{};
    const size_t clamped = std::min(src.size(), MaxSize - 1);
    if (!std::is_constant_evaluated()) {
      memcpy(str._data, src.data(), clamped);
    } else {
      for (size_t i = 0; i < clamped; ++i) {
        str._data[i] = src[i];
      }
    }
    str._data[clamped] = '\0';
    str._size = clamped;
    return str;
  }

public:
  constexpr char* data() noexcept { return _data; }

  constexpr const char* data() const noexcept { return _data; }

  constexpr char* c_str() noexcept { return _data; }

  constexpr const char* c_str() const noexcept { return _data; }

  constexpr std::string_view as_view() const noexcept { return {_data, _size}; }

  constexpr size_t length() const noexcept { return _size; }

  constexpr size_t size() const noexcept { return _size; }

  constexpr void append(std::string_view str) {
    const size_t to_copy = std::min(str.size(), MaxSize - 1 - _size);
    if (to_copy > 0) {
      if (std::is_constant_evaluated()) {
        for (size_t i = 0; i < to_copy; ++i) {
          _data[_size + i] = str[i];
        }
      } else {
        memcpy(_data + _size, str.data(), to_copy);
      }
      _size += to_copy;
      _data[_size] = '\0';
    }
  }

public:
  constexpr char& operator[](size_t idx) {
    if (!std::is_constant_evaluated()) {
      kawa_assert(idx < _size);
    }
    return _data[idx];
  }

  constexpr const char& operator[](size_t idx) const {
    if (!std::is_constant_evaluated()) {
      kawa_assert(idx < _size);
    }
    return _data[idx];
  }

public:
  char _data[MaxSize];
  size_t _size;
};

// decodes one UTF-8 codepoint and advances, returns U+FFFD on invalid bytes
KAWA_INLINE u32 decode_utf8_next(std::string_view& str) noexcept {
  if (str.empty()) {
    return 0;
  }
  const auto b0 = static_cast<u8>(str[0]);
  if (b0 < 0x80) {
    str.remove_prefix(1);
    return b0;
  }
  if ((b0 & 0xE0) == 0xC0 && str.size() >= 2) {
    const auto b1 = static_cast<u8>(str[1]);
    if ((b1 & 0xC0) == 0x80) {
      str.remove_prefix(2);
      return ((b0 & 0x1Fu) << 6) | (b1 & 0x3Fu);
    }
  } else if ((b0 & 0xF0) == 0xE0 && str.size() >= 3) {
    const auto b1 = static_cast<u8>(str[1]);
    const auto b2 = static_cast<u8>(str[2]);
    if ((b1 & 0xC0) == 0x80 && (b2 & 0xC0) == 0x80) {
      str.remove_prefix(3);
      return ((b0 & 0x0Fu) << 12) | ((b1 & 0x3Fu) << 6) | (b2 & 0x3Fu);
    }
  } else if ((b0 & 0xF8) == 0xF0 && str.size() >= 4) {
    const auto b1 = static_cast<u8>(str[1]);
    const auto b2 = static_cast<u8>(str[2]);
    const auto b3 = static_cast<u8>(str[3]);
    if ((b1 & 0xC0) == 0x80 && (b2 & 0xC0) == 0x80 && (b3 & 0xC0) == 0x80) {
      str.remove_prefix(4);
      return ((b0 & 0x07u) << 18) | ((b1 & 0x3Fu) << 12) | ((b2 & 0x3Fu) << 6) | (b3 & 0x3Fu);
    }
  }
  str.remove_prefix(1);
  return 0xFFFDu;
}

} // namespace kawa
