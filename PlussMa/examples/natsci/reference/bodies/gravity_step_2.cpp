#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <algorithm>

namespace mechanics = pluss::subsp::natsci::physics::mechanics;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto mass = [](const pluss::Series &s) { return SeriesQuantity<common::Mass>::from_si(s); };
  const auto length = [](const pluss::Series &s) { return SeriesQuantity<common::Length>::from_si(s); };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto unit_g = ScalarQuantity<common::GravitationalConstant>::from_si(1.0);
  // two bodies of mass 2 and 3 kg, 2 m apart on the x axis, moving sideways with zero total momentum
  const auto pair = mechanics::make(mass(pluss::series::make({2.0, 3.0})), length(pluss::series::make({{0.0, 0.0, 0.0}, {2.0, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 1.5, 0.0}, {0.0, -1.0, 0.0}})));
  out.print_defaults(PrintOptions{}.sci(6));
  const double p1 = 0.97000436, p2 = 0.24308753, w1 = 0.466203685, w2 = 0.43236573;
  const auto start = mechanics::make(mass(pluss::series::make({1.0, 1.0, 1.0})), length(pluss::series::make({{-p1, p2}, {0.0, 0.0}, {p1, -p2}})), speed(pluss::series::make({{w1, w2}, {-2.0 * w1, -2.0 * w2}, {w1, w2}})));
  const double period = 6.32591398;
  const int n = 2000;
  const auto step = ScalarQuantity<common::Time>::from_si(period / n);
  auto b = start;
  double worst = 0.0;
  for (int k = 0; k < n; ++k) {
    b = mechanics::gravity_step(b, step, unit_g);
    worst = std::max(worst, flat(mechanics::total_energy(b, unit_g).si_value().sub(mechanics::total_energy(start, unit_g).si_value()).abs()).front());
  }
  out.writeln("distance from the start after one period =", flat(b.position().si_value().sub(start.position().si_value()).norm(2.0, -1, false)));
  out.writeln("largest energy change along the way =", worst);
}
