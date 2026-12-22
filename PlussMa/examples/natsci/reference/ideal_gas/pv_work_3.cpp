#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>

namespace thermo = pluss::subsp::natsci::physics::thermo;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  using common::TemperaturePoint;
  out.print_defaults(PrintOptions{}.fixed(3));
  pluss::subsp::math::integ::QuadraOptions opt;
  opt.rule = pluss::subsp::math::integ::QuadraRule::GaussLegendre;
  const double g = 1.4, p1 = 1.0e5, v1 = 0.02, v2 = 0.005;
  const auto w = thermo::pv_work([&](const SeriesQuantity<common::Volume> &v) { return SeriesQuantity<common::Pressure>::from_si(v.si_value().reciprocal().mul(v1).pow(g).mul(p1)); }, ScalarQuantity<common::Volume>::from_si(v1), ScalarQuantity<common::Volume>::from_si(v2), opt);
  const double p2 = p1 * std::pow(v1 / v2, g);
  out.writeln("work by quadrature =", w.value.si_value().item<double>(), " J;  closed form (p1 V1 - p2 V2)/(gamma - 1) =", (p1 * v1 - p2 * v2) / (g - 1.0), " J");
}
