#pragma once

// The LAPACK routines the dense solvers call, and the switch that says whether this build has them.
//
// macOS takes them from its system library. Linux and Windows builds that link a LAPACK (the
// project's own dependency pack provides one) define PLUSS_HAS_LAPACK=1, and the same calls
// resolve against it. A build with neither uses the portable routines in linalg_portable.h.

#include <complex>

#if defined(__APPLE__)
#include <vecLib/lapack.h>
#define PLUSS_LINALG_LAPACK 1
namespace pluss::subsp::math::linalg::detail { using lapack_complex = __LAPACK_double_complex; }
#elif defined(PLUSS_HAS_LAPACK) && PLUSS_HAS_LAPACK
#define PLUSS_LINALG_LAPACK 1

extern "C" {
using pluss_lapack_z_ = std::complex<double>;

void dgetrf_(const int*, const int*, double*, const int*, int*, int*);
void dgetri_(const int*, double*, const int*, const int*, double*, const int*, int*);
void dgesv_(const int*, const int*, double*, const int*, int*, double*, const int*, int*);
void dpotrf_(const char*, const int*, double*, const int*, int*);
void dpotri_(const char*, const int*, double*, const int*, int*);
void dpotrs_(const char*, const int*, const int*, const double*, const int*, double*, const int*, int*);
void dtrtrs_(const char*, const char*, const char*, const int*, const int*, const double*, const int*, double*,
             const int*, int*);
void dgeqrf_(const int*, const int*, double*, const int*, double*, double*, const int*, int*);
void dorgqr_(const int*, const int*, const int*, double*, const int*, const double*, double*, const int*, int*);
void dgesdd_(const char*, const int*, const int*, double*, const int*, double*, double*, const int*, double*,
             const int*, double*, const int*, int*, int*);
void dsyevd_(const char*, const char*, const int*, double*, const int*, double*, double*, const int*, int*,
             const int*, int*);

void zgetrf_(const int*, const int*, pluss_lapack_z_*, const int*, int*, int*);
void zgetri_(const int*, pluss_lapack_z_*, const int*, const int*, pluss_lapack_z_*, const int*, int*);
void zgesv_(const int*, const int*, pluss_lapack_z_*, const int*, int*, pluss_lapack_z_*, const int*, int*);
void zpotrf_(const char*, const int*, pluss_lapack_z_*, const int*, int*);
void zgeqrf_(const int*, const int*, pluss_lapack_z_*, const int*, pluss_lapack_z_*, pluss_lapack_z_*, const int*,
             int*);
void zungqr_(const int*, const int*, const int*, pluss_lapack_z_*, const int*, const pluss_lapack_z_*,
             pluss_lapack_z_*, const int*, int*);
void zgesdd_(const char*, const int*, const int*, pluss_lapack_z_*, const int*, double*, pluss_lapack_z_*,
             const int*, pluss_lapack_z_*, const int*, pluss_lapack_z_*, const int*, double*, int*, int*);
void zheevd_(const char*, const char*, const int*, pluss_lapack_z_*, const int*, double*, pluss_lapack_z_*,
             const int*, double*, const int*, int*, const int*, int*);
}

namespace pluss::subsp::math::linalg::detail { using lapack_complex = std::complex<double>; }
#else
#define PLUSS_LINALG_LAPACK 0
#endif
