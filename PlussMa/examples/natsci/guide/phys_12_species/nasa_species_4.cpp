#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace thermo = natsci::physics::thermo;
namespace common = natsci::common;
static pluss::Series vec(std::vector<double> v, std::vector<std::int64_t> shape = {}) { auto s = shape.empty() ? pluss::series::make(v) : pluss::series::make(v, shape); return s.to(pluss::ScalarType::Float64); }
// NASA seven-coefficient polynomials: cp/R = a0 + a1 T + a2 T^2 + a3 T^3 + a4 T^4, with the enthalpy and entropy constants a5, a6
static thermo::SpeciesData nitrogen() {
  pluss::ma::natsci::physics::thermo::SpeciesData s; s.name = "N2"; s.composition = {{"N", 2.0}}; s.molar_mass = 0.0280134; s.t_min = 300.0; s.t_mid = 1000.0; s.t_max = 5000.0;
  s.low = {3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200};
  s.high = {2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800};
  return s;
}
static thermo::SpeciesData oxygen() {
  pluss::ma::natsci::physics::thermo::SpeciesData s; s.name = "O2"; s.composition = {{"O", 2.0}}; s.molar_mass = 0.0319988; s.t_min = 300.0; s.t_mid = 1000.0; s.t_max = 5000.0;
  s.low = {3.78245636, -2.99673416e-3, 9.84730201e-6, -9.68129509e-9, 3.24372837e-12, -1.06394356e3, 3.65767573};
  s.high = {3.28253784, 1.48308754e-3, -7.57966669e-7, 2.09470555e-10, -2.16717794e-14, -1.08845772e3, 5.45323129};
  return s;
}
static thermo::SpeciesData water() {
  pluss::ma::natsci::physics::thermo::SpeciesData s; s.name = "H2O"; s.composition = {{"H", 2.0}, {"O", 1.0}}; s.molar_mass = 0.01801528; s.t_min = 300.0; s.t_mid = 1000.0; s.t_max = 5000.0;
  s.low = {4.19864056, -2.03643410e-3, 6.52040211e-6, -5.48797062e-9, 1.77197817e-12, -3.02937267e4, -8.49032208e-1};
  s.high = {3.03399249, 2.17691804e-3, -1.64072518e-7, -9.70419870e-11, 1.68200992e-14, -3.00042971e4, 4.96677010};
  return s;
}
static thermo::Nasa7 gases() { return thermo::Nasa7({nitrogen(), oxygen(), water()}, vec({300.0})); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto model = gases();
  // outside the declared range the polynomial is still evaluated, silently: check() is what enforces the range
  out.writeln("cp of N2 at 6000 K, no check: ", (model.cp_r(vec({6000.0}))).reshape({-1}).select(0, 0).item<double>() * 8.314, " J/mol/K");
  try { model.check(vec({6000.0})); } catch (const pluss::Error &e) { out.writeln("check at 6000 K: ", e.message()); }
  try { model.check(vec({-5.0})); } catch (const pluss::Error &e) { out.writeln("check at -5 K: ", e.message()); }
  // a value meant as 25 degrees Celsius but typed as kelvin is far outside the fitted range, and props accepts it
  const auto cold = common::TemperaturePoint<pluss::Series>::from_si(vec({25.0}));
  out.writeln("25 K accepted: cp of N2 = ", (pluss::ma::natsci::physics::thermo::props(model, cold).cp.si_value()).reshape({-1}).select(0, 0).item<double>(), " J/mol/K");
  // a model built in double precision with a single-precision temperature
  try { (void)model.cp_r(vec({300.0}).to(pluss::ScalarType::Float32)); } catch (const pluss::Error &e) { out.writeln("dtype: ", e.message()); }
  // two species of the same name, and a molar mass in g/mol instead of kg/mol
  try { (void)pluss::ma::natsci::physics::thermo::Nasa7({nitrogen(), nitrogen()}, vec({300.0})); } catch (const pluss::Error &e) { out.writeln("duplicate: ", e.message()); }
  const auto grams = common::ScalarQuantity<pluss::ma::natsci::physics::thermo::MolarMass>::from_si(28.0134);
  const auto temperature = common::TemperaturePoint<pluss::Series>::from_si(vec({300.0}));
  const auto one = pluss::ma::natsci::physics::thermo::Nasa7({nitrogen()}, vec({300.0}));
  out.writeln("cp of N2 per mass with the molar mass in g/mol (J/kg/K): ", (pluss::ma::natsci::physics::thermo::mass_props(one, temperature, grams).cp.si_value()).reshape({-1}).select(0, 0).item<double>(), " instead of ", (pluss::ma::natsci::physics::thermo::mass_props(one, temperature, common::ScalarQuantity<pluss::ma::natsci::physics::thermo::MolarMass>::from_si(0.0280134)).cp.si_value()).reshape({-1}).select(0, 0).item<double>());
}
