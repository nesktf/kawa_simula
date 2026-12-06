#include <catch2/catch_test_macros.hpp>

#include "model/registry_table.hpp"
#include "util/identifier.hpp"

using namespace kawa;

namespace {

class TestEntry {
public:
  struct create_t {};

  using id_type = PlayerId;
  static constexpr id_type NULL_ID = PLAYER_ID_NONE;

public:
  TestEntry(create_t, PlayerId i, const NamespacedKey& k, i32 v) : id(i), key(k), val(v) {}

public:
  PlayerId id;
  NamespacedKey key;
  i32 val;
};

} // namespace

TEST_CASE("RegistryTable basic operations", "[model/registry]") {
  RegistryTable<TestEntry> table{2};
  auto k1 = NamespacedKey::of("mod", "a");
  auto k2 = NamespacedKey::of("mod", "b");
  auto k3 = NamespacedKey::of("mod", "c");

  auto r1 = table.emplace(TestEntry::create_t{}, k1, 42);
  REQUIRE(r1.has_value());
  CHECK((*r1)->val == 42);
  CHECK(table.find(k1) == (*r1)->id);

  auto dup = table.emplace(TestEntry::create_t{}, k1, 99);
  REQUIRE_FALSE(dup.has_value());
  CHECK(dup.error() == RegistryError::KeyExists);

  REQUIRE(table.emplace(TestEntry::create_t{}, k2, 7).has_value());
  auto full = table.emplace(TestEntry::create_t{}, k3, 8);
  REQUIRE_FALSE(full.has_value());
  CHECK(full.error() == RegistryError::RegistryFull);
}
