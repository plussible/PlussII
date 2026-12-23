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
  out.print_defaults(PrintOptions{}.sci(4));
  const double sigma = std::numbers::pi * 0.36e-9 * 0.36e-9, mu = 0.5 * 39.948 * 1.66053906660e-27;
  const double k = flat(rt::collision_rate(sigma, mu, 0.0, pluss::series::make({300.0})))[0];
  out.writeln("k (m^3/mol/s) =", k, " k (L/mol/s) =", k * 1000.0);
  out.writeln("explicit =", sigma * std::sqrt(8.0 * kb * 300.0 / (std::numbers::pi * mu)) * avogadro);
}
