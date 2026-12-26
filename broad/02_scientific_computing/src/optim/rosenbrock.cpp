#include "02_scientific_computing/optim/rosenbrock.h"

namespace sci {

namespace math = pluss::subsp::math;
using pluss::Series;
static const auto f64 = pluss::ScalarType::Float64;
static Series vec(std::vector<double> v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(f64); }

Series rosenbrock_minimum() {
  const auto result = math::optim::optima(
      [](const Series& p) {
        const Series x = p.slice(-1, 0, 1, 1), y = p.slice(-1, 1, 2, 1);
        return ((y - x.square()).square() * 100.0 + (x * -1.0 + 1.0).square()).sum();
      },
      vec({-1.2, 1.0}));
  return result.params.at("x");
}

}  // namespace sci
