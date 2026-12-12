#pragma once

#include "pluss/ai/compute.h"
#include "pluss/ai/nodej/interfaces.h"
#include "pluss/ai/nodej/types.h"
#include "pluss/codem/series_factory.h"
#include "pluss/detail/result_read.h"

#include <initializer_list>
#include <vector>

namespace pluss::ai::nodej {

// The dtype and platform of an existing Series, for making others to go with it.
inline Config config_like(const Series& other) {
  return Config{}.with_dtype(other.scalar_type()).with_platform(other.platform());
}

// The widest float the platform computes in: 64-bit, except on Metal, which has none.
inline ScalarType wide_on(::pluss::Platform platform) {
  return platform == ::pluss::pMPS ? ScalarType::Float32 : ScalarType::Float64;
}
inline ScalarType wide_for(const Series& x) { return wide_on(x.platform()); }
// The same numbers in the widest float the platform has.
inline Series widen(const Series& x) { return x.to(wide_for(x)); }

// Checks on the values, made to raise on bad ones. Reading their one answer is allowed on a GPU held to no copy-back.
inline bool all_finite(const Series& x) {
  const ::pluss::detail::ResultRead checking;
  return x.isfinite().all().item<bool>();
}

inline bool has_nan(const Series& x) {
  const ::pluss::detail::ResultRead checking;
  return x.isnan().any().item<bool>();
}

// The solvers have no half-precision kernels, so half data is solved in Float32; the rest in its own type.
inline Series for_solver(const Series& x) {
  const ScalarType t = x.scalar_type();
  return t == ScalarType::Float32 || t == ScalarType::Float64 ? x : x.to(ScalarType::Float32);
}

// A one-value Series as a host number, whatever its type and platform.
inline double value_of(const Series& scalar) {
  const ::pluss::detail::ResultRead reading;
  return scalar.to(pluss::pCPU).to(ScalarType::Float64).reshape({}).item<double>();
}

// The numbers of a Series as host doubles, whatever its type and platform.
inline std::vector<double> host_values(const Series& x) {
  const ::pluss::detail::ResultRead reading;
  return x.to(pluss::pCPU).to(ScalarType::Float64).reshape({x.numel()}).host<double>().array().data;
}

// How many of the sorted values are below (or, when inclusive, at most) each query, by sorting them together.
[[nodiscard]] inline Series ranked_among(const Series& sorted_column, const Series& query, bool inclusive) {
  const std::int64_t n = sorted_column.numel();
  const std::int64_t m = query.numel();
  const Series joined = inclusive ? sorted_column.unite(std::vector<Series>{query}, 0) : query.unite(std::vector<Series>{sorted_column}, 0);
  const Series order = joined.argsort(0, false, true);
  const Series inverse = order.argsort(0, false, true);
  const Series position = inclusive ? inverse.slice(0, n, n + m) : inverse.slice(0, 0, m);
  const Series among_queries = query.argsort(0, false, true).argsort(0, false, true);
  return position - among_queries;
}

// Moves or converts a model's learned Series. Whole numbers keep their type.
inline Status move_fitted(const Placement& where, std::initializer_list<Series*> fitted) {
  if (where.type && *where.type != ScalarType::Float32 && *where.type != ScalarType::Float64) {
    return Status::invalid_argument("pluss::ai: a model computes in Float32 or Float64.");
  }
  const auto floating = [](const Series& x) {
    const ScalarType t = x.scalar_type();
    return t == ScalarType::Float16 || t == ScalarType::BFloat16 || t == ScalarType::Float32 || t == ScalarType::Float64;
  };
  for (Series* state : fitted) {
    if (!state->defined()) continue;
    const Platform platform = where.platform.value_or(state->platform());
    const ScalarType type = where.type && floating(*state) ? *where.type : state->scalar_type();
    const std::string problem = ::pluss::ai::detail::move_problem(*state, platform, type);
    if (!problem.empty()) return Status::invalid_argument(problem);
  }
  if (where.dry) return Status::success();
  for (Series* state : fitted) {
    if (!state->defined()) continue;
    const ScalarType type = where.type && floating(*state) ? *where.type : state->scalar_type();
    *state = state->to(where.platform.value_or(state->platform()), type);
  }
  return Status::success();
}

}  // namespace pluss::ai::nodej
