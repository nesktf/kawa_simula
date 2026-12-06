#pragma once

#include "core.hpp"

namespace kawa {

class RNGEngine {
public:
  static constexpr u64 DEFAULT_SEED = 0x9E3779B97F4A7C15ULL;

public:
  RNGEngine(u64 seed_val = DEFAULT_SEED) noexcept;

public:
  void set_seed(u64 seed_val) noexcept;

  u64 next_u64() noexcept;

  // [0, 1)
  f64 next_f64() noexcept;

  // [-1, 1)
  f64 next_sf64() noexcept;

  // [min, max)
  f64 range_f64(f64 min_val, f64 max_val) noexcept;

  // [min, max]
  i64 range_i64(i64 min_val, i64 max_val) noexcept;

  bool next_bool() noexcept;

  bool chance(f64 p) noexcept;

  i32 sign() noexcept;

  // [0, 2*pi)
  f64 angle() noexcept;

  Vec2f32 dir() noexcept;

private:
  Array<u64, 4> _s{};
};

} // namespace kawa
