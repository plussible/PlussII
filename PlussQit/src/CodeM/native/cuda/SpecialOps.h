#pragma once

namespace pluss::codem {
class Series;
}

namespace pluss::codem::native::cuda {

// The special functions of compat/SpecialMath.h, one element at a time on the device. `x` and `out` (and `y` for the
// functions of two Series) are contiguous Float64 of one shape. `p` is the order where a function takes one. Returns false
// when the operands do not fit.
enum class Special { ErfInv, ErfcInv, I0, I1, IntegerBesselI, Sinc, Digamma, Polygamma, Airy, BesselJ, BesselY, BesselI,
                     BesselK, MvLGamma, Zeta, IGamma, IGammaC, SignBit, NextAfter, NextAfterF, FrexpMantissa, FrexpExponent };
bool run_special(Special op, const Series& x, const Series& y, double p, Series& out);

// The integer functions of two Series on the device; all three are contiguous Int64 of one shape.
enum class Integer { Gcd, Lcm, ShiftLeft, ShiftRight };
bool run_integer(Integer op, const Series& x, const Series& y, Series& out);

}  // namespace pluss::codem::native::cuda
