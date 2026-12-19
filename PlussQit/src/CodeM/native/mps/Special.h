#pragma once

#include "CodeM/core/Series.h"

namespace pluss::codem::native::mps {

// Special functions on Metal, one element at a time in float32 (Metal has no double). `x`, `y` and `out` are contiguous
// Float32 of one shape (`out` is Int32 for FrexpExponent); `p` is the order where a function takes one. Bessel functions of
// real order and the Airy function need double precision and are not here.
enum class Special { ErfInv, ErfcInv, I0, I1, IntegerBesselI, Sinc, Digamma, Polygamma, Zeta, IGamma, IGammaC,
                     FrexpMantissa, FrexpExponent };

bool supports_special(Special op) noexcept;
bool run_special(Special op, const Series& x, const Series& y, double p, Series& out);

} // namespace pluss::codem::native::mps
