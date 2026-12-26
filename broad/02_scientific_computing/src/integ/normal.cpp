#include "02_scientific_computing/integ/normal.h"

#include <cmath>

namespace sci {

namespace math = pluss::subsp::math;
using pluss::Series;

double normal_mass(double a, double b) {
  const math::integ::IntegrandFn density = [](const Series& x) { return (x.square() * -0.5).exp() / std::sqrt(2.0 * 3.14159265358979323846); };
  return math::integ::quadra(density, a, b).value.item<double>();
}

}  // namespace sci
