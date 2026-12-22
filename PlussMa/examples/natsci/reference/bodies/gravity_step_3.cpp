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
  const auto r = pluss::series::make({{{-0.5, 0.0, 0.0}, {0.5, 0.0, 0.0}}, {{-1.0, 0.0, 0.0}, {1.0, 0.0, 0.0}}, {{-2.0, 0.0, 0.0}, {2.0, 0.0, 0.0}}});
  const auto v = pluss::series::make({{{0.0, -std::sqrt(0.5), 0.0}, {0.0, std::sqrt(0.5), 0.0}}, {{0.0, -std::sqrt(0.25), 0.0}, {0.0, std::sqrt(0.25), 0.0}}, {{0.0, -std::sqrt(0.125), 0.0}, {0.0, std::sqrt(0.125), 0.0}}});
  const auto start = mechanics::make(mass(pluss::series::make({1.0, 1.0})), length(r), speed(v));
  // all three have the same angular period fraction: step through the period of the smallest one
  const double period = 2.0 * std::numbers::pi / std::sqrt(2.0);
  const int n = 400;
  auto b = start;
  for (int k = 0; k < n; ++k) b = mechanics::gravity_step(b, ScalarQuantity<common::Time>::from_si(period / n), unit_g);
  out.writeln("total energy of the three (before) =", flat(mechanics::total_energy(start, unit_g).si_value()));
  out.writeln("total energy of the three (after)  =", flat(mechanics::total_energy(b, unit_g).si_value()));
}
