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
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto t = pluss::series::make({298.15});
  const auto j = pluss::series::arange(0, 400, 1, f64);
  const double x = hc * 1.9313 / (kb * 298.15);
  const auto exact = j.mul(2.0).add(1.0).mul(j.mul(j.add(1.0)).mul(-x).exp()).sum();
  const double q = flat(rt::rotational_linear(1.9313, 1.0, t))[0];
  out.writeln("closed form =", q, " exact sum =", exact.item<double>(), " difference =", exact.item<double>() - q, " (1/3 expected)");
}
