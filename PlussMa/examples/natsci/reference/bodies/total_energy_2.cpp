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
  // two unit masses one unit apart on a circular orbit about their common centre, with the constant G = 1
  const double v = std::sqrt(0.5);
  const auto binary = mechanics::make(mass(pluss::series::make({1.0, 1.0})), length(pluss::series::make({{-0.5, 0.0, 0.0}, {0.5, 0.0, 0.0}})), speed(pluss::series::make({{0.0, -v, 0.0}, {0.0, v, 0.0}})));
  out.print_defaults(PrintOptions{}.sci(3));
  const double period = 2.0 * std::numbers::pi / std::sqrt(2.0);
  for (int n : {100, 200, 400}) {
    auto b = binary;
    const auto step = ScalarQuantity<common::Time>::from_si(period / n);
    for (int k = 0; k < n; ++k) b = mechanics::gravity_step(b, step, unit_g);
    out.writeln(n, "steps, energy change =", flat(mechanics::total_energy(b, unit_g).si_value().sub(mechanics::total_energy(binary, unit_g).si_value())));
  }
}
