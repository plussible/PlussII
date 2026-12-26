#include "02_scientific_computing/linalg/poisson.h"

namespace sci {

namespace math = pluss::subsp::math;
using pluss::Series;
static const auto f64 = pluss::ScalarType::Float64;
static Series vec(std::vector<double> v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(f64); }

static Series shift_in(const Series& x, bool from_left) {
  const std::int64_t n = x.size(-1);
  const Series zero = pluss::series::zeros_like(x.slice(-1, 0, 1, 1));
  return from_left ? zero.unite({x.slice(-1, 0, n - 1, 1)}, -1) : x.slice(-1, 1, n, 1).unite({zero}, -1);
}

Series poisson_solution(std::int64_t n, std::int64_t* iterations) {
  const Series b = pluss::series::zeros({n}, f64) + 1.0;
  math::krylov::CgOptions options;
  options.max_iterations = 4 * n;
  options.relative_tolerance = 1e-12;
  const auto result = math::krylov::cg([](const Series& x) { return x * 2.0 - shift_in(x, true) - shift_in(x, false); }, b, {-1}, options);
  if (iterations) *iterations = static_cast<std::int64_t>(result.iterations);
  return result.solution;
}

}  // namespace sci
