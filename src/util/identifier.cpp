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

  const auto check_namespace = [](char c) -> bool {
    return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
  };
  for (char c : ns) {
    if (!check_namespace(c)) {
      return {unexpect, "Invalid character in namespace"};
    }
  }

  const auto check_name = [](char c) -> bool {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
           c == '_' || c == '-' || c == '/' || c == '.';
  };
  for (char c : name) {
    if (!check_name(c)) {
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

  // colon + null terminator
  kawa_assert(namespace_str.size() + 1 + name_str.size() < MAX_KEY_LENGTH);

  auto key = KeyString::from_view(namespace_str);
  auto colon_pos = static_cast<u8>(namespace_str.size());
  key.append(":");
  key.append(name_str);

  return {create_t(), key, colon_pos, fnv1_hash(key.as_view())};
}

SvExpect<LangKey> LangKey::parse(std::string_view str) {
  // TODO
}

LangKey LangKey::of(std::string_view namespace_str, std::string_view value_str) {
  // TODO
}

} // namespace kawa
