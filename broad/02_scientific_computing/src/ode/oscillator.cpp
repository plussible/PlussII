#include "02_scientific_computing/ode/oscillator.h"

namespace sci {

namespace math = pluss::subsp::math;
using pluss::Series;
static const auto f64 = pluss::ScalarType::Float64;
static Series vec(std::vector<double> v) { return pluss::make_series(v, {static_cast<std::int64_t>(v.size())}).to(f64); }

Series oscillator(double t_end, std::int64_t steps) {
  const math::ode::OdeFn rhs = [](double, const Series& y, const Series&) {
    return y.slice(-1, 1, 2, 1).unite({y.slice(-1, 0, 1, 1) * -1.0}, -1);
  };
  math::ode::OdeOptions options;
  options.steps = steps;
  return math::ode::fluxa(rhs, vec({1.0, 0.0}), 0.0, t_end, pluss::series::undefined(), options).y_final.squeeze();
}

}  // namespace sci
