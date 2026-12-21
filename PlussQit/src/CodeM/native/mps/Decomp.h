#pragma once

#include "CodeM/core/Series.h"

namespace pluss::codem::native::mps {

// Matrix decompositions on Metal, in float32, one matrix per call. Inputs are contiguous Float32 on the GPU.

// Householder QR, in the LAPACK convention (the diagonal of R takes the sign opposite to the pivot). `a` is m x n.
// q is m x (reduced ? min(m, n) : m), r is (reduced ? min(m, n) : m) x n with zeros below the diagonal.
struct QrRaw { Series q; Series r; };
bool supports_qr(const Series& a) noexcept;
QrRaw qr_raw(const Series& a, bool reduced);

// One-sided Jacobi SVD of the matrix whose COLUMNS are the rows of `at` (n x m, any shape). Returns, unsorted, the
// rotated rows scaled to unit length (ut, n x m; a zero row stays zero), the singular values (s, n) and the right
// singular vectors as rows (vt, n x n): A = ut^T diag(s) vt.
struct JacobiSvdRaw { Series ut; Series s; Series vt; };
bool supports_svd(const Series& at) noexcept;
JacobiSvdRaw svd_raw(const Series& at);

// Cyclic Jacobi eigenvalues and eigenvectors of the full symmetric n x n matrix `a`. Returns, unsorted, the eigenvalues
// (w, n) and the eigenvectors as rows (vt, n x n).
struct EighRaw { Series w; Series vt; };
bool supports_eigh(const Series& a) noexcept;
EighRaw eigh_raw(const Series& a);

} // namespace pluss::codem::native::mps
