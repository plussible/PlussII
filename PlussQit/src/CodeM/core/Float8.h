#pragma once
#include <cstdint>
#include <cmath>
#include <cstring>

namespace pluss::codem {

// Two float8 storage formats (CPU). Compute policy: upcast to float32 for math kernels.
// These are *storage* types; exact arithmetic follows float32 after conversion.

struct Float8E4M3FN final { std::uint8_t x{}; }; // E4M3FN (no inf; NaN supported)
struct Float8E5M2 final { std::uint8_t x{}; };   // E5M2 (inf + NaN supported)

inline float float8e4m3fn_to_float(Float8E4M3FN v) noexcept {
  // Layout: 1 sign, 4 exponent (bias 7), 3 mantissa. "FN" means no inf; only magnitude 0x7F is NaN.
  const std::uint8_t b = v.x;
  const std::uint8_t s = (b >> 7) & 0x1;
  const std::uint8_t e = (b >> 3) & 0xF;
  const std::uint8_t m = b & 0x7;
  if (e == 0) {
    if (m == 0) return s ? -0.0f : 0.0f;
    // subnormal: exponent = 1-bias
    const float frac = (float)m / 8.0f;
    float out = std::ldexp(frac, -6); // 2^(1-bias) * (m/8), bias=7 -> 2^-6
    return s ? -out : out;
  }
  if (e == 0xF && m == 7) {
    // No inf in this format; treat as NaN
    return std::nanf("");
  }
  // normal
  const int exp = (int)e - 7;
  const float frac = 1.0f + (float)m / 8.0f;
  float out = std::ldexp(frac, exp);
  return s ? -out : out;
}

namespace detail {
// Round once from binary32. A carry can advance a subnormal into the
// normal range or advance a normal to the next exponent.
template<unsigned bits, int bias, unsigned limit>
inline std::uint8_t encode_fp8(float value) noexcept {
  std::uint32_t u;
  std::memcpy(&u, &value, sizeof(u));
  const unsigned sign = (u >> 24) & 0x80u;
  const unsigned magnitude = u & 0x7fffffffu;
  if (magnitude > 0x7f800000u) return bits == 3 ? 0x7fu : sign | 0x7du;
  const int exponent = int(magnitude >> 23) - 127 + bias;
  if (exponent < -int(bits)) return sign;
  if (exponent > int(limit >> bits)) return sign | limit;
  const unsigned shift = 23 - bits + (exponent <= 0 ? 1 - exponent : 0);
  const unsigned mantissa = (u & 0x7fffffu) | (exponent <= 0 ? 0x800000u : 0u);
  const unsigned lsb = (mantissa >> shift) & 1u;
  const unsigned rounded = (mantissa + (1u << (shift-1)) - 1u + lsb) >> shift;
  const unsigned encoded = (exponent > 0 ? unsigned(exponent) << bits : 0u) + rounded;
  return sign | (encoded > limit ? limit : encoded);
}
} // namespace detail

inline Float8E4M3FN float8e4m3fn_from_float(float f) noexcept {
  // Preserve the Series saturation policy, including infinities.
  return {detail::encode_fp8<3,7,0x7e>(f)};
}

inline float float8e5m2_to_float(Float8E5M2 v) noexcept {
  // Layout: 1 sign, 5 exponent (bias 15), 2 mantissa.
  const std::uint8_t b = v.x;
  const std::uint8_t s = (b >> 7) & 0x1;
  const std::uint8_t e = (b >> 2) & 0x1F;
  const std::uint8_t m = b & 0x3;
  if (e == 0) {
    if (m == 0) return s ? -0.0f : 0.0f;
    // subnormal exponent = 1-bias = -14
    const float frac = (float)m / 4.0f;
    float out = std::ldexp(frac, -14);
    return s ? -out : out;
  }
  if (e == 0x1F) {
    if (m == 0) return s ? -INFINITY : INFINITY;
    return std::nanf("");
  }
  const int exp = (int)e - 15;
  const float frac = 1.0f + (float)m / 4.0f;
  float out = std::ldexp(frac, exp);
  return s ? -out : out;
}

inline Float8E5M2 float8e5m2_from_float(float f) noexcept {
  return {detail::encode_fp8<2,15,0x7c>(f)};
}

} // namespace pluss::codem
