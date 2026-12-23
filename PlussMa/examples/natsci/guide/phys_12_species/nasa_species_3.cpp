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
  thermo::SpeciesData s; s.name = "N2"; s.composition = {{"N", 2.0}}; s.molar_mass = 0.0280134; s.t_min = 300.0; s.t_mid = 1000.0; s.t_max = 5000.0;
  s.low = {3.29867700, 1.40824040e-3, -3.96322200e-6, 5.64151500e-9, -2.44485400e-12, -1.02089990e3, 3.95037200};
  s.high = {2.92664000, 1.48797680e-3, -5.68476000e-7, 1.00970380e-10, -6.75335100e-15, -9.22797700e2, 5.98052800};
  return s;
}
static thermo::SpeciesData oxygen() {
  thermo::SpeciesData s; s.name = "O2"; s.composition = {{"O", 2.0}}; s.molar_mass = 0.0319988; s.t_min = 300.0; s.t_mid = 1000.0; s.t_max = 5000.0;
  s.low = {3.78245636, -2.99673416e-3, 9.84730201e-6, -9.68129509e-9, 3.24372837e-12, -1.06394356e3, 3.65767573};
  s.high = {3.28253784, 1.48308754e-3, -7.57966669e-7, 2.09470555e-10, -2.16717794e-14, -1.08845772e3, 5.45323129};
  return s;
}
static thermo::SpeciesData water() {
  thermo::SpeciesData s; s.name = "H2O"; s.composition = {{"H", 2.0}, {"O", 1.0}}; s.molar_mass = 0.01801528; s.t_min = 300.0; s.t_mid = 1000.0; s.t_max = 5000.0;
  s.low = {4.19864056, -2.03643410e-3, 6.52040211e-6, -5.48797062e-9, 1.77197817e-12, -3.02937267e4, -8.49032208e-1};
  s.high = {3.03399249, 2.17691804e-3, -1.64072518e-7, -9.70419870e-11, 1.68200992e-14, -3.00042971e4, 4.96677010};
  return s;
}
static thermo::Nasa7 gases() { return thermo::Nasa7({nitrogen(), oxygen(), water()}, vec({300.0})); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const auto model = gases();
  // the polynomial changes at 1000 K; the two pieces fit each other to the digits of the coefficients
  const auto below = model.eval(vec({999.999}));
  const auto above = model.eval(vec({1000.001}));
  out.writeln("cp/R just below and above 1000 K, water: ", (below.cp_r).reshape({-1}).select(0, 2).item<double>(), " and ", (above.cp_r).reshape({-1}).select(0, 2).item<double>());
  out.writeln("h/RT just below and above 1000 K, water: ", (below.h_rt).reshape({-1}).select(0, 2).item<double>(), " and ", (above.h_rt).reshape({-1}).select(0, 2).item<double>());
  // a field of temperatures keeps its shape; the species axis is appended
  const auto field = model.eval(vec({400.0, 600.0, 800.0, 1200.0, 1600.0, 2000.0}, {2, 3}));
  out.writeln("shape of cp/R for a [2, 3] temperature field = ", field.cp_r.sizes());
  out.writeln("g/RT from the model for N2 at 400 K: ", (model.g_rt(vec({400.0}))).reshape({-1}).select(0, 0).item<double>(), ", from h/RT - s/R: ", (model.h_rt(vec({400.0}))).reshape({-1}).select(0, 0).item<double>() - (model.s_r(vec({400.0}))).reshape({-1}).select(0, 0).item<double>());
  // heat capacity of water vapour across the range: it grows as vibrations are excited
  out.writeln("cp of water vapour (J/mol/K) at 300, 600, 1200, 2400 K = ", model.cp_r(vec({300.0, 600.0, 1200.0, 2400.0})).select(-1, 2).mul(8.31446261815324));
}
