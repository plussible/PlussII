#pragma once

// Draws that give the same numbers on every platform. std::mt19937 and std::mt19937_64 are fixed by the standard, but
// std::shuffle and the *_distribution classes are not: libc++ and libstdc++ turn the same stream into different
// permutations and different numbers. These turn the generator's raw 64-bit words into bounded integers, unit
// doubles and shuffles by one fixed rule.

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>

namespace pluss::detail {

// One 64-bit word from any generator, whether it makes 32 or 64 bits at a time.
template <class Rng>
[[nodiscard]] inline std::uint64_t portable_word(Rng& rng) {
  if constexpr (Rng::max() - Rng::min() >= 0xFFFFFFFFFFFFFFFFull) {
    return static_cast<std::uint64_t>(rng() - Rng::min());
  } else {
    const std::uint64_t high = static_cast<std::uint64_t>(rng() - Rng::min());
    const std::uint64_t low = static_cast<std::uint64_t>(rng() - Rng::min());
    return (high << 32) | (low & 0xFFFFFFFFull);
  }
}

// An integer in [0, bound), without bias (rejection on the short tail).
template <class Rng>
[[nodiscard]] inline std::uint64_t portable_below(Rng& rng, std::uint64_t bound) {
  if (bound <= 1) return 0;
  const std::uint64_t limit = (0 - bound) % bound;  // 2^64 mod bound
  for (;;) {
    const std::uint64_t word = portable_word(rng);
    const unsigned __int128 product = static_cast<unsigned __int128>(word) * bound;
    if (static_cast<std::uint64_t>(product) >= limit) return static_cast<std::uint64_t>(product >> 64);
  }
}

// A double in [0, 1) with 53 random bits.
template <class Rng>
[[nodiscard]] inline double portable_unit(Rng& rng) {
  return static_cast<double>(portable_word(rng) >> 11) * 0x1.0p-53;
}

// Fisher-Yates over a random-access range.
template <class It, class Rng>
inline void portable_shuffle(It first, It last, Rng& rng) {
  const std::ptrdiff_t n = last - first;
  for (std::ptrdiff_t i = n - 1; i > 0; --i) {
    const std::ptrdiff_t j = static_cast<std::ptrdiff_t>(portable_below(rng, static_cast<std::uint64_t>(i) + 1));
    using std::swap;
    swap(first[i], first[j]);
  }
}

}  // namespace pluss::detail
