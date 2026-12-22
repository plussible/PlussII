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
  out.print_defaults(PrintOptions{}.fixed(9));
  const auto b = mechanics::make(pair.mass(), pair.position(), speed(pair.velocity().si_value().add(pluss::series::make({1.0, 2.0, 0.0}))));
  auto c = b;
  const auto step = ScalarQuantity<common::Time>::from_si(0.01);
  for (int k = 0; k < 100; ++k) c = mechanics::gravity_step(c, step, unit_g);
  const auto predicted = mechanics::center(b).si_value().add(mechanics::center_speed(b).si_value().mul(1.0));
  out.writeln("centre after 1 s =", flat(mechanics::center(c).si_value()));
  out.writeln("predicted        =", flat(predicted));
}
