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
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto spring = [](const mechanics::Bodies &b) { return common::SeriesQuantity<common::Acceleration>::from_si(b.position().si_value().neg()); };
  auto b = mechanics::make(mass(pluss::series::make({1.0})), length(pluss::series::make({{1.0, 0.0, 0.0}})), speed(pluss::series::make({{0.0, 0.0, 0.0}})));
  const auto step = ScalarQuantity<common::Time>::from_si(0.01);
  for (int k = 0; k < 100; ++k) b = mechanics::leapfrog(b, step, spring);
  out.writeln("x =", flat(b.position().si_value()), " cos 1 =", std::cos(1.0), " error =", flat(b.position().si_value()).front() - std::cos(1.0));
}
