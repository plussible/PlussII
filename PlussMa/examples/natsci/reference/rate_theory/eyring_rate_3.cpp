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
  const auto dg = pluss::series::make({60000.0});
  const auto t = pluss::series::make({298.15});
  out.writeln("m = 2, c0 = 1000 mol/m^3 (m^3/mol/s) =", flat(rt::eyring_rate(dg, t, 1.0, 2.0))[0]);
  out.writeln("same in L/mol/s =", 1000.0 * flat(rt::eyring_rate(dg, t, 1.0, 2.0))[0], " m = 1 value =", flat(rt::eyring_rate(dg, t))[0]);
  out.writeln("m = 2, c0 = 1 mol/m^3 =", flat(rt::eyring_rate(dg, t, 1.0, 2.0, 1.0))[0]);
}
