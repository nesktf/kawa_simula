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
  if (name_str.empty() || ns_str.empty()) {
    return nullopt;
  }
  if (ns_str.size() > MAX_NAMESPACE_LENGTH) {
    return nullopt;
  }
  if (name_str.size() > MAX_NAME_LENGTH) {
    return nullopt;
  }
  auto combined = KeyString::from_view(ns_str);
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
  if (val_str.empty() || ns_str.empty()) {
    return nullopt;
  }
  if (ns_str.size() > NamespacedKey::MAX_NAMESPACE_LENGTH) {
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

} // namespace kawa
