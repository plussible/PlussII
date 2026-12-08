#pragma once

#include "CodeM/core/SeriesSlim.h"

#include <cstdint>
#include <span>
#include <utility>

// Operations that move elements about, on the device. Each returns false when it has no kernel for the operands (the
// caller then takes the reported CPU route) and raises for operands that are wrong on any platform.
namespace pluss::codem::native::cuda {

// out[i] = input[i with its `dim` coordinate replaced by index[i]]; `out` has the shape of `index`.
bool run_gather(const Series& input, std::int64_t dim, const Series& index, Series& out);
// self[i with its `dim` coordinate replaced by index[i]] = src[i], or += src[i] when `add`.
bool run_scatter(Series& self, std::int64_t dim, const Series& index, const Series& src, bool add);
// torch.scatter_reduce_ into `self`; negative indices count from the end. `initial` is used when `has_initial`.
enum class Reduce { Sum, Prod, Mean, Max, Min };
bool run_scatter_reduce(Series& self, std::int64_t dim, const Series& index, const Series& src, Reduce reduce,
                        bool include_self, bool has_initial, double initial);
// For every u[row, i] in [0, 1): the first category of cdf[row, :] (running sums) that u times the row's total falls in.
bool run_draw(const Series& cdf, const Series& u, Series& out);
// a [batch, m, k] times b [batch, k, n] into out [batch, m, n], for what cuBLAS does not take.
bool run_batched_matmul(const Series& a, const Series& b, Series& out);
// The parts one after another along `dim` of `out`.
bool run_cat(std::span<const Series> parts, std::int64_t dim, Series& out);
// The parts side by side in a new dimension `dim` of `out`.
bool run_stack(std::span<const Series> parts, std::int64_t dim, Series& out);

// Running sums (or products) along `dim`; `in` and `out` have the same shape and dtype.
bool run_scan(const Series& in, std::int64_t dim, bool product, Series& out);
// `in` read backwards along `dim`.
bool run_flip(const Series& in, std::int64_t dim, Series& out);
enum class Classify { NaN, Inf, Finite };
bool run_classify(Classify what, const Series& in, Series& out);
// The elements of `value` where `mask` holds, in order; both broadcast. Undefined when there is no kernel.
Series run_masked_select(const Series& value, const Series& mask);
// The coordinates [count, rank] of the nonzero elements. Undefined when there is no kernel.
Series run_nonzero(const Series& in);
// Values and positions of `in` sorted along `dim`, equal values in their first order, NaN above every number.
// Both undefined when there is no kernel.
std::pair<Series, Series> run_sort(const Series& in, std::int64_t dim, bool descending);
// The distinct values of `in` in ascending order. Undefined when there is no kernel.
Series run_unique(const Series& in);

} // namespace pluss::codem::native::cuda
