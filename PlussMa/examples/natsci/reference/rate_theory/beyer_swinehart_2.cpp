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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto rho = rt::beyer_swinehart({100, 150}, 1000);
  const auto counts = flat(rho);
  double worst = 0.0;
  for (int e = 0; e < 1000; ++e) {
    int pairs = 0;
    for (int n1 = 0; 100 * n1 <= e; ++n1)
      for (int n2 = 0; 100 * n1 + 150 * n2 <= e; ++n2) pairs += (100 * n1 + 150 * n2 == e);
    worst = std::max(worst, std::abs(counts[static_cast<std::size_t>(e)] - pairs));
  }
  out.writeln("largest difference over 1000 bins =", worst);
}
