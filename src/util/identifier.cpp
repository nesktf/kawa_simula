#include "util/identifier.hpp"

#include <fmt/format.h>

namespace kawa {

namespace {

constexpr u64 fnv1_hash(std::string_view str) {
  u64 hash = 14695981039346656037ULL;
  for (char c : str) {
    hash ^= static_cast<u8>(c);
    hash *= 1099511628211ULL;
  }
  return hash;
}

constexpr bool is_namespace_char(char c) noexcept {
  return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
}

constexpr bool is_name_char(char c) noexcept {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
         c == '-' || c == '/' || c == '.';
}

constexpr bool is_lang_value_char(char c) noexcept {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
         c == '-' || c == '.';
}

bool validate_mod_id(std::string_view mod_id) {
  if (mod_id.empty() || mod_id.size() > ModId::MAX_LENGTH) {
    return false;
  }
  for (char c : mod_id) {
    if (!is_namespace_char(c)) {
      return false;
    }
  }
  return true;
}

} // namespace

Optional<NamespacedKey> NamespacedKey::parse(std::string_view str) {
  if (str.empty()) {
    return nullopt;
  }
  if (str.size() >= BUFF_LENGTH) {
    return nullopt;
  }

  const auto colon = str.find(':');
  if (colon == std::string_view::npos) {
    return nullopt;
  }
  auto ns = str.substr(0, colon);
  if (ns.empty()) {
    return nullopt;
  }
  auto name = str.substr(colon + 1);
  if (name.empty()) {
    return nullopt;
  }

  for (char c : ns) {
    if (!is_namespace_char(c)) {
      return nullopt;
    }
  }
  for (char c : name) {
    if (!is_name_char(c)) {
      return nullopt;
    }
  }

  return of(ns, name);
}

Optional<NamespacedKey> NamespacedKey::resolve(std::string_view ns_str,
                                               std::string_view name_str) {
  if (!validate_mod_id(ns_str)) {
    return nullopt;
  }
  if (name_str.empty() || name_str.size() > MAX_NAME_LENGTH) {
    return nullopt;
  }
  auto combined = KeyString::from_view(ns_str);
  combined.append(":");
  combined.append(name_str);
  return parse(combined.as_view());
}

Optional<NamespacedKey> NamespacedKey::resolve(const ModId& id, std::string_view name_str) {
  if (name_str.empty() || name_str.size() > MAX_NAME_LENGTH) {
    return nullopt;
  }
  auto combined = KeyString::from_view(id.as_view());
  combined.append(":");
  combined.append(name_str);
  return parse(combined.as_view());
}

NamespacedKey NamespacedKey::of(std::string_view namespace_str, std::string_view name_str) {
  kawa_assert(!namespace_str.empty() && !name_str.empty());
  kawa_assert(name_str.size() <= MAX_NAME_LENGTH);
  kawa_assert(namespace_str.size() <= MAX_NAMESPACE_LENGTH);
  kawa_assert(namespace_str.size() + 1 + name_str.size() < BUFF_LENGTH);

  auto key = KeyString::from_view(namespace_str);
  auto colon_pos = static_cast<u8>(namespace_str.size());
  key.append(":");
  key.append(name_str);

  return {create_t(), key, colon_pos, fnv1_hash(key.as_view())};
}

Optional<LangKey> LangKey::parse(std::string_view str) {
  if (str.empty()) {
    return nullopt;
  }

  const auto dot = str.find('.');
  if (dot == std::string_view::npos || dot == 0) {
    return nullopt; // empty namespace
  }
  if (dot > NamespacedKey::MAX_NAMESPACE_LENGTH) {
    return nullopt;
  }

  const auto ns = str.substr(0, dot);
  const auto val = str.substr(dot + 1);
  if (val.empty()) {
    return nullopt;
  }

  for (char c : ns) {
    if (!is_namespace_char(c)) {
      return nullopt;
    }
  }
  for (char c : val) {
    if (!is_lang_value_char(c)) {
      return nullopt;
    }
  }

  return of(ns, val);
}

Optional<LangKey> LangKey::resolve(std::string_view ns_str, std::string_view val_str) {
  if (!validate_mod_id(ns_str)) {
    return nullopt;
  }
  if (val_str.empty()) {
    return nullopt;
  }
  auto combined = fmt::format("{}.{}", ns_str, val_str);
  return parse(combined);
}

LangKey LangKey::of(std::string_view namespace_str, std::string_view value_str) {
  kawa_assert(!namespace_str.empty() && !value_str.empty());
  kawa_assert(namespace_str.size() <= NamespacedKey::MAX_NAMESPACE_LENGTH);

  std::string full;
  full.reserve(namespace_str.size() + 1 + value_str.size());
  full.append(namespace_str);
  full.push_back('.');
  full.append(value_str);

  const u64 hash = fnv1_hash(full);
  return {create_t(), std::move(full), hash, static_cast<u8>(namespace_str.size())};
}

Optional<LangKey> LangKey::resolve(const ModId& id, std::string_view val_str) {
  if (val_str.empty()) {
    return nullopt;
  }
  auto combined = fmt::format("{}.{}", id.as_view(), val_str);
  return parse(combined);
}

ModId NamespacedKey::mod_id() const noexcept {
  return ModId::of(key_namespace());
}

ModId LangKeyView::mod_id() const noexcept {
  return ModId::of(key_namespace());
}

ModId LangKey::mod_id() const noexcept {
  return ModId::of(key_namespace());
}

Optional<ModId> ModId::parse(std::string_view str) {
  if (!validate_mod_id(str)) {
    return nullopt;
  }
  return {in_place, create_t(), KeyString::from_view(str), fnv1_hash(str)};
}

ModId ModId::of(std::string_view str) {
  kawa_assert(validate_mod_id(str));
  return {create_t(), KeyString::from_view(str), fnv1_hash(str)};
}

ModId ModId::from_namespaced(const NamespacedKey& key) {
  return {create_t(), KeyString::from_view(key.key_namespace()), fnv1_hash(key.key_namespace())};
}

ModId ModId::from_lang_key(LangKeyView view) {
  return {create_t(), KeyString::from_view(view.key_namespace()), fnv1_hash(view.key_namespace())};
}

} // namespace kawa
