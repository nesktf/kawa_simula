#include <catch2/catch_test_macros.hpp>

#include "util/rng.hpp"

using namespace kawa;

TEST_CASE("RNGEngine determinism and ranges", "[util/rng]") {
  RNGEngine a{12345};
  RNGEngine b{12345};

  for (int i = 0; i < 64; ++i) {
    CHECK(a.next_u64() == b.next_u64());
  }

  for (int i = 0; i < 128; ++i) {
    const f64 f = a.next_f64();
    CHECK(f >= 0.0);
    CHECK(f < 1.0);

    const i64 n = a.range_i64(-5, 5);
    CHECK(n >= -5);
    CHECK(n <= 5);

    const i32 s = a.sign();
    CHECK((s == -1 || s == 1));
  }
}
