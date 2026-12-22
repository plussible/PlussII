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
  const auto t = TemperaturePoint<pluss::Series>::from_si(pluss::make_series({300.0}));
  const auto p = thermo::mass_props(model, t, ScalarQuantity<thermo::MolarMass>::from_si(0.0280134));
  const auto cp = ScalarQuantity<thermo::SpecificHeat>::from_si(p.cp.si_value().reshape({1}).items<double>()[0]);
  const auto cv = ScalarQuantity<thermo::SpecificHeat>::from_si(cp.si_value() - thermo::gas_const(ScalarQuantity<thermo::MolarMass>::from_si(0.0280134)).si_value());
  out.writeln("cp =", cp.si_value(), " J/(kg K), cv =", cv.si_value(), " J/(kg K), gamma =", thermo::heat_ratio(cp, cv).si_value());
}
