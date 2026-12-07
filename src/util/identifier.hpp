#pragma once

#include "util/string.hpp"

namespace kawa {

class ModId;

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
  static constexpr size_t MAX_NAMESPACE_LENGTH = 24;
  static constexpr size_t MAX_NAME_LENGTH = 38;
  static constexpr size_t BUFF_LENGTH = MAX_NAMESPACE_LENGTH + MAX_NAME_LENGTH + 2; // colon + null
  using KeyString = InlineString<BUFF_LENGTH>;

public:
  static Optional<NamespacedKey> parse(std::string_view str);
  static Optional<NamespacedKey> resolve(std::string_view ns_str, std::string_view name_str);
  static Optional<NamespacedKey> resolve(const ModId& id, std::string_view name_str);
  static NamespacedKey of(std::string_view ns_str, std::string_view name_str);

public:
  NamespacedKey(create_t, const KeyString& key, u8 colon_pos, u64 hash) noexcept :
      _key(key), _hash(hash), _colon_pos(colon_pos) {}

public:
  std::string_view key_namespace() const noexcept { return _key.as_view().substr(0, _colon_pos); }

  std::string_view key_name() const noexcept { return _key.as_view().substr(_colon_pos + 1); }

  std::string_view as_view() const noexcept { return _key.as_view(); }

  u64 hash() const noexcept { return _hash; }

  ModId mod_id() const noexcept;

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

class LangKey;

class LangKeyView {
private:
  friend LangKey;

public:
  struct Hash {
    size_t operator()(const LangKeyView& k) const noexcept {
      return static_cast<size_t>(k.hash());
    }
  };

public:
  explicit LangKeyView(const LangKey& key);

public:
  u64 hash() const noexcept { return _hash; }

  std::string_view as_str_view() const noexcept { return _str; }

  std::string_view key_namespace() const noexcept { return _str.substr(0, _namespace_pos); }

  std::string_view key_value() const noexcept { return _str.substr(_namespace_pos + 1); }

  ModId mod_id() const noexcept;

public:
  bool operator==(const LangKeyView& other) const noexcept {
    return _hash == other._hash && as_str_view() == other.as_str_view();
  }

  bool operator!=(const LangKeyView& other) const noexcept { return !(*this == other); }

  bool operator<(const LangKeyView& other) const noexcept {
    return as_str_view() < other.as_str_view();
  }

private:
  std::string_view _str;
  u64 _hash;
  u8 _namespace_pos;
};

class LangKey {
private:
  struct create_t {};

  friend LangKeyView;

public:
  struct Hash {
    size_t operator()(const LangKey& k) const noexcept { return static_cast<size_t>(k.hash()); }
  };

public:
  static Optional<LangKey> parse(std::string_view str);
  static Optional<LangKey> resolve(std::string_view ns_str, std::string_view val_str);
  static Optional<LangKey> resolve(const ModId& id, std::string_view name_str);
  static LangKey of(std::string_view namespace_str, std::string_view value_str);

public:
  explicit LangKey(LangKeyView view) :
      _str{view._str}, _hash(view._hash), _namespace_pos(view._namespace_pos) {}

  LangKey(create_t, std::string&& str, u64 hash, u8 namespace_pos) :
      _str(std::move(str)), _hash(hash), _namespace_pos(namespace_pos) {}

public:
  u64 hash() const noexcept { return _hash; }

  std::string_view as_str_view() const noexcept { return _str; }

  std::string_view key_namespace() const noexcept {
    return std::string_view(_str).substr(0, _namespace_pos);
  }

  std::string_view key_value() const noexcept {
    return std::string_view(_str).substr(_namespace_pos + 1);
  }

  ModId mod_id() const noexcept;

public:
  operator LangKeyView() const noexcept { return LangKeyView{*this}; }

  bool operator==(const LangKey& other) const noexcept {
    return _hash == other._hash && as_str_view() == other.as_str_view();
  }

  bool operator!=(const LangKey& other) const noexcept { return !(*this == other); }

  bool operator<(const LangKey& other) const noexcept {
    return as_str_view() < other.as_str_view();
  }

private:
  std::string _str;
  u64 _hash;
  u8 _namespace_pos;
};

inline LangKeyView::LangKeyView(const LangKey& key) :
    _str(key._str), _hash(key._hash), _namespace_pos(key._namespace_pos) {}

class ModId {
private:
  struct create_t {};

public:
  struct Hash {
    size_t operator()(const ModId& k) const noexcept { return static_cast<size_t>(k.hash()); }
  };

public:
  static constexpr size_t MAX_LENGTH = 24;
  using KeyString = InlineString<MAX_LENGTH + 1>;

public:
  static Optional<ModId> parse(std::string_view str);
  static ModId of(std::string_view str);
  static ModId from_namespaced(const NamespacedKey& key);
  static ModId from_lang_key(LangKeyView view);

public:
  ModId(create_t, const KeyString& key, u64 hash) : _key(key), _hash(hash) {}

public:
  std::string_view as_view() const noexcept { return _key.as_view(); }

  u64 hash() const noexcept { return _hash; }

public:
  bool operator==(const ModId& other) const noexcept {
    return _hash == other._hash && as_view() == other.as_view();
  }

  bool operator!=(const ModId& other) const noexcept { return !(*this == other); }

  bool operator<(const ModId& other) const noexcept { return as_view() < other.as_view(); }

private:
  KeyString _key;
  u64 _hash;
};

} // namespace kawa
