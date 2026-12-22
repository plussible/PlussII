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
  out.print_defaults(PrintOptions{}.sci(3));
  thermo::SpeciesData n2;
  n2.name = "N2"; n2.composition = {{"N", 2.0}}; n2.molar_mass = 0.0280134; n2.t_min = 300.0; n2.t_mid = 1000.0; n2.t_max = 5000.0;
  n2.low = {3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200};
  n2.high = {2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800};
  thermo::SpeciesData o2;
  o2.name = "O2"; o2.composition = {{"O", 2.0}}; o2.molar_mass = 0.0319988; o2.t_min = 300.0; o2.t_mid = 1000.0; o2.t_max = 5000.0;
  o2.low = {3.78245636, -2.99673416e-3, 9.84730201e-6, -9.68129509e-9, 3.24372837e-12, -1.06394356e3, 3.65767573};
  o2.high = {3.28253784, 1.48308754e-3, -7.57966669e-7, 2.09470555e-10, -2.16717794e-14, -1.08845772e3, 5.45323129};
  const thermo::Nasa7 model({n2, o2}, pluss::make_series({300.0}));
  const auto t = pluss::make_series({400.0, 800.0, 1500.0});
  const auto p = thermo::props(model, TemperaturePoint<pluss::Series>::from_si(t));
  out.writeln("shape of cp =", p.cp.si_value().sizes());
  const auto gap = p.g.si_value().sub(p.h.si_value().sub(p.s.si_value().mul(t.unsqueeze(-1)))).abs().amax();
  out.writeln("largest |g - (h - T s)| =", gap.item<double>(), " J/mol");
}
