#pragma once

#include "MSharp/Parallel.h"
#include <cstdint>

namespace pluss::codem::native::cpu {

// The input is contiguous. Keep the scalar in the input precision and select
// operand order outside the inner loop so subtraction and division stay exact.
template<class T, class Op>
void scalar_span(const T* src, T* dst, std::int64_t n, T value, bool left, Op op) {
  pluss::msharp::parallel_for(0, n, 1LL << 17, [=](auto first, auto last) {
    if (left) {
      for (auto i = first; i < last; ++i) dst[i] = op(value, src[i]);
    } else {
      for (auto i = first; i < last; ++i) dst[i] = op(src[i], value);
    }
  });
}

} // namespace pluss::codem::native::cpu
