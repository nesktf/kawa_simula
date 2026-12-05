#include "util/identifier.hpp"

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

SvExpect<NamespacedKey> NamespacedKey::parse(std::string_view str) {
  if (str.empty()) {
    return {unexpect, "Identifier string is empty"};
  }
  if (str.size() >= MAX_KEY_LENGTH) {
    return {unexpect, "Identifier string exceeds max length"};
  }

  const auto colon = str.find(':');
  if (colon == std::string_view::npos) {
    return {unexpect, "Namespace cannot be empty"};
  }
  auto ns = str.substr(0, colon);
  if (ns.empty()) {
    return {unexpect, "Namespace cannot be empty"};
  }
  auto name = str.substr(colon + 1);
  if (name.empty()) {
    return {unexpect, "Identifier name cannot be empty"};
  }

  for (char c : ns) {
    if (!is_namespace_char(c)) {
      return {unexpect, "Invalid character in namespace"};
    }
  }
  for (char c : name) {
    if (!is_name_char(c)) {
      return {unexpect, "Invalid character in identifier name"};
    }
  }

  return of(ns, name);
}

SvExpect<NamespacedKey> NamespacedKey::resolve(std::string_view str, std::string_view default_ns) {
  if (str.empty()) {
    return {unexpect, "Identifier string is empty"};
  }
  if (str.find(':') != std::string_view::npos) {
    return parse(str);
  }
  if (default_ns.empty()) {
    return {unexpect, "Namespace cannot be empty"};
  }
  if (default_ns.size() + 1 + str.size() >= MAX_KEY_LENGTH) {
    return {unexpect, "Identifier string exceeds max length"};
  }
  auto combined = KeyString::from_view(default_ns);
  combined.append(":");
  combined.append(str);
  return parse(combined.as_view());
}

NamespacedKey NamespacedKey::of(std::string_view namespace_str, std::string_view name_str) {
  kawa_assert(!namespace_str.empty() && !name_str.empty());
  kawa_assert(namespace_str.size() + 1 + name_str.size() < MAX_KEY_LENGTH);

  auto key = KeyString::from_view(namespace_str);
  auto colon_pos = static_cast<u8>(namespace_str.size());
  key.append(":");
  key.append(name_str);

  return {create_t(), key, colon_pos, fnv1_hash(key.as_view())};
}

SvExpect<LangKey> LangKey::parse(std::string_view str) {
  if (str.empty()) {
    return {unexpect, "LangKey string is empty"};
  }

  const auto dot = str.find('.');
  if (dot == std::string_view::npos || dot == 0) {
    return {unexpect, "LangKey namespace cannot be empty"};
  }
  if (dot > 255) {
    return {unexpect, "LangKey namespace exceeds max length"};
  }

  const auto ns = str.substr(0, dot);
  const auto val = str.substr(dot + 1);
  if (val.empty()) {
    return {unexpect, "LangKey value cannot be empty"};
  }

  for (char c : ns) {
    if (!is_namespace_char(c)) {
      return {unexpect, "Invalid character in LangKey namespace"};
    }
  }
  for (char c : val) {
    if (!is_lang_value_char(c)) {
      return {unexpect, "Invalid character in LangKey value"};
    }
  }

  return of(ns, val);
}

LangKey LangKey::of(std::string_view namespace_str, std::string_view value_str) {
  kawa_assert(!namespace_str.empty() && !value_str.empty());
  kawa_assert(namespace_str.size() <= 255);

  std::string full;
  full.reserve(namespace_str.size() + 1 + value_str.size());
  full.append(namespace_str);
  full.push_back('.');
  full.append(value_str);

  const u64 hash = fnv1_hash(full);
  return {create_t(), std::move(full), hash, static_cast<u8>(namespace_str.size())};
}

} // namespace kawa
