#pragma once

#include <cstdint>
#include <iosfwd>

namespace pluss::codem::native::cpu::blas {

enum class Provider : std::uint8_t {
  None = 0,
  Accelerate = 1,
  OpenBLAS = 2,
  OneMKL = 3,
  CBLAS = 4,
};

Provider provider() noexcept;
const char* provider_name() noexcept;
bool available() noexcept;
void print_runtime(std::ostream& out);
int openblas_threads() noexcept;

// Leading dimensions are in elements. A transpose never conjugates.
struct Layout {
  std::int64_t leading;
  bool transposed = false;
};

bool gemm_f32(const float* a, const float* b, float* c,
              std::int64_t m, std::int64_t n, std::int64_t k) noexcept;
bool gemm_f32(const float* a, const float* b, float* c,
              std::int64_t m, std::int64_t n, std::int64_t k, Layout left, Layout right) noexcept;

bool gemm_f64(const double* a, const double* b, double* c,
              std::int64_t m, std::int64_t n, std::int64_t k) noexcept;
bool gemm_f64(const double* a, const double* b, double* c,
              std::int64_t m, std::int64_t n, std::int64_t k, Layout left, Layout right) noexcept;

// Complex product of row-major matrices, c [m,n] = a [m,k] * b [k,n]; the arguments point at pairs (real, imaginary) of
// floats or doubles. False if there is no BLAS or a size does not fit in it, and nothing is done.
bool gemm_c64(const void* a, const void* b, void* c, std::int64_t m, std::int64_t n, std::int64_t k) noexcept;
bool gemm_c64(const void* a, const void* b, void* c, std::int64_t m, std::int64_t n, std::int64_t k, Layout left, Layout right) noexcept;
bool gemm_c128(const void* a, const void* b, void* c, std::int64_t m, std::int64_t n, std::int64_t k) noexcept;
bool gemm_c128(const void* a, const void* b, void* c, std::int64_t m, std::int64_t n, std::int64_t k, Layout left, Layout right) noexcept;

// c [m,n] = beta * c + op(a) [m,k] * op(b) [k,n], all row major; op transposes where asked. False if there is no BLAS
// or a size does not fit in it, and nothing is done.
bool gemm(const float* a, bool transpose_a, const float* b, bool transpose_b, float* c,
          std::int64_t m, std::int64_t n, std::int64_t k, float beta) noexcept;

bool gemm(const double* a, bool transpose_a, const double* b, bool transpose_b, double* c,
          std::int64_t m, std::int64_t n, std::int64_t k, double beta) noexcept;

} // namespace pluss::codem::native::cpu::blas

