#pragma once

#include <cstdint>
#include <string_view>

namespace pluss::codem::native::cpu::dispatch {

// Keep machine capabilities separate from the variants built for a kernel.
struct Features {
  bool neon = false;
  bool avx2 = false;
  bool avx512f = false;
  bool f16c = false;
  bool avx512bw = false;
};

constexpr bool can_read_xcr0(std::uint32_t ecx) noexcept {
  constexpr unsigned mask = (1u << 26) | (1u << 27) | (1u << 28); // XSAVE, OSXSAVE, AVX
  return (ecx & mask) == mask;
}

// Pure decoding also lets tests model a host missing OS register support.
constexpr Features decode_x86(std::uint32_t ecx, std::uint32_t ebx7, std::uint64_t xcr0) noexcept {
  const bool ymm = can_read_xcr0(ecx) && (xcr0 & 0x6) == 0x6;
  const bool avx2 = ymm && (ebx7 & (1u << 5));
  const bool zmm = (xcr0 & 0xe0) == 0xe0; // mask, upper ZMM, high registers
  const bool foundation = avx2 && zmm && (ebx7 & (1u << 16));
  return {false, avx2, foundation, ymm && (ecx & (1u << 29)),
          foundation && (ebx7 & (1u << 30))};
}

enum class Route { Baseline, Neon, Avx2, Avx512, Accelerate };

struct Variants {
  Features built;
  bool accelerate = false;
};

struct Selection {
  Route route;
  bool rejected;
};

const Features& capabilities() noexcept;
const char* name(Route route) noexcept;
Selection select(Features cpu, Variants variants, std::string_view request) noexcept;

// Plain pointers keep target-specific vector types out of the ABI.
template<class T>
using Binary = void (*)(const T*, const T*, T*, std::int64_t);
template<class T>
struct SpanOps {
  Binary<T> add;
  Binary<T> mul;
  T (*sum_native)(const T*, std::int64_t);
  Binary<T> sub;
  Binary<T> div;
};
struct Arithmetic {
  Selection selected;
  SpanOps<float> f32;
  SpanOps<double> f64;
  std::string_view requested = "auto";
};

Variants arithmetic_variants() noexcept;
const Arithmetic& arithmetic() noexcept;

} // namespace pluss::codem::native::cpu::dispatch
