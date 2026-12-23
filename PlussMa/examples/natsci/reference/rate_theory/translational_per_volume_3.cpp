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
  const auto mass = pluss::series::make({4.0026, 39.948, 131.293}).mul(1.66053906660e-27);
  const auto q = rt::translational_per_volume(mass, pluss::series::full({3}, 298.15, f64));
  out.writeln("q / V =", flat(q));
  out.writeln("relative to helium =", flat(q.div(q.select(0, 0))), " (m / m_He)^1.5 =", flat(mass.div(mass.select(0, 0)).pow(1.5)));
}
