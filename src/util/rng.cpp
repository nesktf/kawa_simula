#include "util/rng.hpp"

#include <ranmath/ran.hpp>

namespace kawa {

RNGEngine::RNGEngine(u64 seed_val) noexcept {
  set_seed(seed_val);
}

void RNGEngine::set_seed(u64 seed_val) noexcept {
  // SplitMix64 seeding for xoshiro256**
  auto splitmix = [&seed_val]() noexcept -> u64 {
    u64 z = (seed_val += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
  };
  _s[0] = splitmix();
  _s[1] = splitmix();
  _s[2] = splitmix();
  _s[3] = splitmix();
}

namespace {

constexpr u64 rotl(u64 x, i32 k) noexcept {
  return (x << k) | (x >> (64 - k));
}

} // namespace

u64 RNGEngine::next_u64() noexcept {
  const u64 result = rotl(_s[1] * 5, 7) * 9;
  const u64 t = _s[1] << 17;

  _s[2] ^= _s[0];
  _s[3] ^= _s[1];
  _s[1] ^= _s[2];
  _s[0] ^= _s[3];

  _s[2] ^= t;
  _s[3] = rotl(_s[3], 45);
  return result;
}

f64 RNGEngine::next_f64() noexcept {
  return static_cast<f64>(next_u64() >> 11) * (1.0 / 9007199254740992.0);
}

f64 RNGEngine::next_sf64() noexcept {
  return next_f64() * 2.0 - 1.0;
}

f64 RNGEngine::range_f64(f64 min_val, f64 max_val) noexcept {
  if (max_val <= min_val) {
    return min_val;
  }
  return min_val + next_f64() * (max_val - min_val);
}

i64 RNGEngine::range_i64(i64 min_val, i64 max_val) noexcept {
  if (max_val <= min_val) {
    return min_val;
  }
  const u64 span = static_cast<u64>(max_val - min_val) + 1ULL;
  return min_val + static_cast<i64>(next_u64() % span);
}

bool RNGEngine::next_bool() noexcept {
  return (next_u64() & 1ULL) != 0;
}

bool RNGEngine::chance(f64 p) noexcept {
  if (p <= 0.0) {
    return false;
  }
  if (p >= 1.0) {
    return true;
  }
  return next_f64() < p;
}

i32 RNGEngine::sign() noexcept {
  return next_bool() ? 1 : -1;
}

f64 RNGEngine::angle() noexcept {
  return next_f64() * (2.0 * ran::pi<f64>);
}

Vec2f32 RNGEngine::dir() noexcept {
  const f32 a = static_cast<f32>(angle());
  return {ran::cos(a), ran::sin(a)};
}

} // namespace kawa
