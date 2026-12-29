#pragma once
// Vector kernels for contiguous float32 and float64 data on systems that have no vendor vector library (Linux, Windows).
// The instruction set is chosen once at run time from what the processor supports.
//
// Accuracy rules, checked by the tests next to these kernels:
//  - add, sub, mul, div, neg, abs, relu and sqrt give the same bits as the scalar operation.
//  - The float32 functions below are computed in float64 vectors and rounded once to float32, so they agree with the C library to
//    about half a unit in the last place. Any vector that holds a value outside the range checked for the function (not a number,
//    infinity, zero or a negative number for a logarithm, a very large argument) is computed value by value with the C library.
//  - There are no float64 versions of the functions, which stay on the C library.
#include <cstddef>

namespace pluss::codem::native::cpu::hwy_kernels {

// Name of the instruction set the run-time choice picked, for example "AVX2".
const char* target_name();

// o[i] = a[i] (op) b[i]. o may be the same array as a or b.
void add(const float* a, const float* b, float* o, std::size_t n);
void sub(const float* a, const float* b, float* o, std::size_t n);
void mul(const float* a, const float* b, float* o, std::size_t n);
void div(const float* a, const float* b, float* o, std::size_t n);
void add(const double* a, const double* b, double* o, std::size_t n);
void sub(const double* a, const double* b, double* o, std::size_t n);
void mul(const double* a, const double* b, double* o, std::size_t n);
void div(const double* a, const double* b, double* o, std::size_t n);

// o[i] = f(x[i]). o may be the same array as x. relu passes a not-a-number through and turns negative zero into positive zero.
void neg(const float* x, float* o, std::size_t n);
void abs(const float* x, float* o, std::size_t n);
void relu(const float* x, float* o, std::size_t n);
void sqrt(const float* x, float* o, std::size_t n);
void neg(const double* x, double* o, std::size_t n);
void abs(const double* x, double* o, std::size_t n);
void relu(const double* x, double* o, std::size_t n);
void sqrt(const double* x, double* o, std::size_t n);

// float32 only. See the accuracy rules above.
void exp(const float* x, float* o, std::size_t n);
void exp2(const float* x, float* o, std::size_t n);
void expm1(const float* x, float* o, std::size_t n);
void log(const float* x, float* o, std::size_t n);
void log2(const float* x, float* o, std::size_t n);
void log10(const float* x, float* o, std::size_t n);
void log1p(const float* x, float* o, std::size_t n);
void sin(const float* x, float* o, std::size_t n);
void cos(const float* x, float* o, std::size_t n);
void tanh(const float* x, float* o, std::size_t n);
void sinh(const float* x, float* o, std::size_t n);

}  // namespace pluss::codem::native::cpu::hwy_kernels
