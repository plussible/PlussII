#pragma once

#include "CodeM/core/SeriesSlim.h"

namespace pluss::codem::native::mps {

// The LU factors of a square Float32 matrix, both on the Metal device; pivots[i] is the row exchanged with row i
// (counted from 0).
struct LuFactors {
  Series lu;
  Series pivots;
};

bool supports_lu_solver(const Series& a) noexcept;
bool supports_lu_solve(const Series& a, const Series& b) noexcept;
Series lu_solve(const Series& a, const Series& b);
Series lu_inverse(const Series& a);
LuFactors lu_factor(const Series& a);

bool supports_cholesky_factor(const Series& a) noexcept;
Series cholesky_factor(const Series& a, bool upper);
bool supports_cholesky_solve(const Series& factor, const Series& b) noexcept;
Series cholesky_solve(const Series& factor, const Series& b, bool upper);
// x with a x = b, reading the triangle of `a` that `upper` names (its diagonal taken as ones when `unit`).
Series triangular_solve(const Series& a, const Series& b, bool upper, bool unit);

} // namespace pluss::codem::native::mps
