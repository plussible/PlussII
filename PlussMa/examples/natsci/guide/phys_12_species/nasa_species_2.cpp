#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace thermo = natsci::physics::thermo;
namespace common = natsci::common;
static pluss::Series vec(std::vector<double> v, std::vector<std::int64_t> shape = {}) { auto s = shape.empty() ? pluss::series::make(v) : pluss::series::make(v, shape); return s.to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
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
  const auto temperature = common::TemperaturePoint<pluss::Series>::from_si(vec({300.0, 800.0, 1500.0, 2500.0}));
  // the same properties per kilogram: one molar mass for each species
  const auto masses = common::SeriesQuantity<thermo::MolarMass>::from_si(vec({0.0280134, 0.0319988, 0.01801528}));
  const auto m = thermo::mass_props(model, temperature, masses);
  const auto cp = flat(m.cp.si_value());
  out.writeln("temperature (K)       = ", std::vector<double>{300.0, 800.0, 1500.0, 2500.0});
  std::vector<double> n2, o2, h2o;
  for (int i = 0; i < 4; ++i) { n2.push_back(cp[3 * i]); o2.push_back(cp[3 * i + 1]); h2o.push_back(cp[3 * i + 2]); }
  out.writeln("cp of N2 (J/kg/K)     = ", n2);
  out.writeln("cp of O2 (J/kg/K)     = ", o2);
  out.writeln("cp of H2O (J/kg/K)    = ", h2o);
  // air is about 79 % N2 and 21 % O2 by mole; its heat ratio falls as it gets hot, where a constant 1.4 would be wrong
  const auto molar = thermo::props(model, temperature);
  const auto mc = flat(molar.cp.si_value());
  const double r = 8.31446261815324;
  std::vector<double> gamma, sound;
  const double T[4] = {300.0, 800.0, 1500.0, 2500.0};
  for (int i = 0; i < 4; ++i) {
    const double cp_air = 0.79 * mc[3 * i] + 0.21 * mc[3 * i + 1];
    const double g = cp_air / (cp_air - r);
    gamma.push_back(g);
    sound.push_back(std::sqrt(g * (r / 0.02884) * T[i]));
  }
  out.writeln("heat ratio of air     = ", gamma);
  out.writeln("speed of sound (m/s)  = ", sound);
}
