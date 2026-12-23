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
  const auto rho = rt::beyer_swinehart({400, 700, 1100, 1500, 1900}, 12201);
  const double product = 400.0 * 700.0 * 1100.0 * 1500.0 * 1900.0, half = 0.5 * (400.0 + 700.0 + 1100.0 + 1500.0 + 1900.0);
  for (const int e : {6000, 9000, 12000})
    out.writeln("E =", e, " mean rho over 400 cm^-1 =", flat(rho.slice(0, e - 200, e + 200, 1).mean())[0], " classical =", std::pow(e + half, 4.0) / (24.0 * product));
}
