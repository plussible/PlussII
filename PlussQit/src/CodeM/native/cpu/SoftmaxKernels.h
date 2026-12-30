#pragma once
#include "CodeM/core/SeriesSlim.h"

namespace pluss::codem::native::cpu {
  Series shifted_integer_logits(const Series& input, const Series& maxima, std::int64_t dim);
  // softmax/log_softmax over dim for floating dtypes (float/half/bf16/double). Complex unsupported.
  Series softmax(const Series& a, std::int64_t dim);
  Series log_softmax(const Series& a, std::int64_t dim);
  Series logsumexp(const Series& a, std::int64_t dim, bool keepdim=false);
}
