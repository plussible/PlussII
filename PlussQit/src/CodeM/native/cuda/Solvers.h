#pragma once

#include "CodeM/core/SeriesSlim.h"

#include <utility>

// Dense linear algebra on the device, for one matrix at a time (float32, float64, complex64 or complex128); float16 inputs are solved in
// float32. cuSOLVER and cuBLAS do the work. The results are differentiated by the callers.
namespace pluss::codem::native::cuda::solvers {

// Whether these can run `a`: the libraries are there and `a` is a device matrix of a supported type.
bool take(const Series& a);

Series cholesky(const Series& a, bool upper);
// x with a x = b, for a square `a` (b a vector or a matrix).
Series solve(const Series& a, const Series& b);
Series cholesky_solve(const Series& factor, const Series& b, bool upper);
Series triangular_solve(const Series& a, const Series& b, bool upper, bool unit);
Series inverse(const Series& a);
Series det(const Series& a);
// log det (complex for a complex matrix: log |det| + i arg det).
Series logdet(const Series& a);
// {sign, log |det|}
Series slogdet(const Series& a);
std::pair<Series, Series> qr(const Series& a, bool reduced);
struct Svd { Series u, s, vh; };
Svd svd(const Series& a, bool full_matrices);
// Eigenvalues ascending, eigenvectors in the columns.
std::pair<Series, Series> eigh(const Series& a, bool upper);
Series pinverse(const Series& a, double rcond);

} // namespace pluss::codem::native::cuda::solvers
