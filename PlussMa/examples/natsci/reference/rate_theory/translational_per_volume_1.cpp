#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <algorithm>

namespace rt = pluss::subsp::natsci::chemistry::rate_theory;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace chemistry = pluss::subsp::natsci::chemistry;
  namespace rt = chemistry::rate_theory;
  namespace dynamics = pluss::subsp::natsci::common::dynamics;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto f64 = pluss::ScalarType::Float64;
  // exact SI constants for the checks that follow
  const double kb = 1.380649e-23, planck = 6.62607015e-34, avogadro = 6.02214076e23, gas = kb * avogadro, light = 2.99792458e10; // light in cm/s
  const double hc = planck * light; // J per cm^-1
  out.print_defaults(PrintOptions{}.sci(5));
  const double mass = 39.948 * 1.66053906660e-27;
  const auto q = rt::translational_per_volume(mass, pluss::series::make({300.0}));
  out.writeln("q / V (1/m^3) =", flat(q)[0], " thermal wavelength (pm) =", std::pow(flat(q)[0], -1.0 / 3.0) * 1e12);
  out.writeln("explicit =", std::pow(2.0 * std::numbers::pi * mass * kb * 300.0 / (planck * planck), 1.5));
}
