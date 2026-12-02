#pragma once

#include "util/string.hpp"

namespace kawa {

class NamespacedKey {
private:
  struct create_t {};

public:
  struct Hash {
    size_t operator()(const NamespacedKey& k) const noexcept {
      return static_cast<size_t>(k.hash());
    }
  };

public:
  static constexpr size_t MAX_KEY_LENGTH = 64;
  using KeyString = InlineString<MAX_KEY_LENGTH>;

public:
  static SvExpect<NamespacedKey> parse(std::string_view str);
  static NamespacedKey of(std::string_view namespace_str, std::string_view name_str);

public:
  NamespacedKey(create_t, const KeyString& key, u8 colon_pos, u64 hash) noexcept :
      _key(key), _hash(hash), _colon_pos(colon_pos) {}

public:
  std::string_view key_namespace() const noexcept;
  std::string_view key_name() const noexcept;

  std::string_view as_view() const noexcept { return _key.as_view(); }

  u64 hash() const noexcept { return _hash; }

public:
  bool operator==(const NamespacedKey& other) const noexcept {
    return _hash == other._hash && as_view() == other.as_view();
  }

  bool operator!=(const NamespacedKey& other) const noexcept { return !(*this == other); }

  bool operator<(const NamespacedKey& other) const noexcept { return as_view() < other.as_view(); }

private:
  KeyString _key;
  u64 _hash;
  u8 _colon_pos;
};

} // namespace kawa
