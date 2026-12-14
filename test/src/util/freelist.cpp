#include <catch2/catch_test_macros.hpp>

#include "util/freelist.hpp"

using namespace kawa;

TEST_CASE("Freelist handle packing round-trips zero index", "[util/freelist]") {
  const auto handle = pack_freelist_handle(0, 1);
  const auto [idx, gen] = unpack_freelist_handle(handle);
  CHECK(idx == 0);
  CHECK(gen == 1);
}

TEST_CASE("Freelist tracks generations across removals", "[util/freelist]") {
  Freelist<int> list;
  const auto first = list.emplace(10);
  const auto second = list.emplace(20);

  REQUIRE(list.has(first));
  REQUIRE(list.has(second));
  CHECK(*list.get(first) == 10);
  CHECK(*list.get(second) == 20);

  REQUIRE(list.remove(first));
  CHECK_FALSE(list.has(first));
  CHECK(list.has(second));

  const auto third = list.emplace(30);
  CHECK_FALSE(list.has(first));
  CHECK(list.has(third));
  CHECK(*list.get(third) == 30);

  size_t count = 0;
  list.for_each([&](int& value, FreelistHandle) {
    ++count;
    CHECK(value >= 20);
  });
  CHECK(count == 2);
}
