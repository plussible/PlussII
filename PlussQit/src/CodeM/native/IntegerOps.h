#pragma once

namespace pluss::codem {
class Series;
}

namespace pluss::codem::native {

// The integer functions computed one element at a time on a GPU. IsPrime and LeastFactor read `x` alone.
enum class Integer { Gcd, Lcm, ShiftLeft, ShiftRight, IsPrime, LeastFactor };

namespace mps {
// `x`, `y` and `out` are contiguous Int64 of one shape on the Metal device. Returns false when the operands do not fit.
bool run_integer(Integer op, const Series& x, const Series& y, Series& out);
}  // namespace mps

}  // namespace pluss::codem::native
