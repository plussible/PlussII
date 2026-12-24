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
  const auto f64 = pluss::ScalarType::Float64;
  // exact SI constants for the checks that follow
  const double kb = 1.380649e-23, planck = 6.62607015e-34, avogadro = 6.02214076e23, gas = kb * avogadro, light = 2.99792458e10; // light in cm/s
  const double hc = planck * light; // J per cm^-1
  out.print_defaults(PrintOptions{}.sci(5));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto t = pluss::series::make({600.0});
  const double a = rt::high_pressure_limit(rt::rrkm(rho_r, rho_t, 3500, t)).reshape({-1}).select(0, 0).item<double>();
  const double b = rt::high_pressure_limit(rt::rrkm(rho_r, rho_t, 4000, t)).reshape({-1}).select(0, 0).item<double>();
  const double c = rt::high_pressure_limit(rt::rrkm(rho_r, rho_t, 4500, t)).reshape({-1}).select(0, 0).item<double>();
  out.writeln("k_inf =", a, b, c, " ratios =", b / a, c / b, " expected =", std::exp(-500.0 * hc / (kb * 600.0)));
}
