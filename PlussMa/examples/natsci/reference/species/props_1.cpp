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
  out.print_defaults(PrintOptions{}.fixed(4));
  thermo::SpeciesData n2;
  n2.name = "N2"; n2.composition = {{"N", 2.0}}; n2.molar_mass = 0.0280134; n2.t_min = 300.0; n2.t_mid = 1000.0; n2.t_max = 5000.0;
  n2.low = {3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200};
  n2.high = {2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800};
  const thermo::Nasa7 model({n2}, pluss::make_series({300.0}));
  const auto t = pluss::make_series({300.0, 1000.0, 2000.0});
  const auto p = thermo::props(model, TemperaturePoint<pluss::Series>::from_si(t));
  const auto cp = p.cp.si_value().reshape({3});
  out.writeln("cp (J/(mol K)) =", cp.items<double>());
  // cp / R = a0 + a1 T + ... + a4 T^4 with the low set at 300 K and 1000 K, the high set at 2000 K
  const auto hi = t.pow(2.0).mul(-5.68476000e-7).add(t.mul(1.48797680e-3)).add(2.92664000).add(t.pow(3.0).mul(1.00970380e-10)).add(t.pow(4.0).mul(-6.75335100e-15)).mul(8.31446261815324);
  out.writeln("high set by hand (J/(mol K)) =", hi.items<double>(), " (the third value applies at 2000 K)");
}
