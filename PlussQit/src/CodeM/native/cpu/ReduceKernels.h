#pragma once
#include "CodeM/core/SeriesSlim.h"

namespace pluss::codem::native::cpu {
  void moments_cpu(const Series& a, Series& out, std::int64_t width, bool unbiased, bool root);
  void mean_other(const Series& a, Series& out, std::int64_t count, std::int64_t stride);
  void mean_dim_float(const Series& a, std::int64_t dim, Series& out);
  void sum_dim(const Series& a, std::int64_t dim, Series& out);
  void prod_dim(const Series& a, std::int64_t dim, Series& out);
  void amax_dim(const Series& a, std::int64_t dim, Series& out);
  void amin_dim(const Series& a, std::int64_t dim, Series& out);
  void all_dim(const Series& a, std::int64_t dim, Series& out);
  void any_dim(const Series& a, std::int64_t dim, Series& out);

  void sum_all(const Series& a, Series& out);
  void mean_all(const Series& a, Series& out);
}
