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
  out.print_defaults(PrintOptions{}.sci(6));

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const double t = 600.0, x = hc / (kb * t);
  const auto r = rt::rrkm(rho_r, rho_t, 4000, pluss::series::make({t}));
  const double kinf = flat(rt::high_pressure_limit(r))[0];
  const double qr = rt::vibrational(pluss::series::make({153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}), pluss::series::zeros({}, f64).add(t)).item<double>();
  const double qt = rt::vibrational(pluss::series::make({153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 773.0}), pluss::series::zeros({}, f64).add(t)).item<double>();
  const double tst = kb * t / planck * qt / qr * std::exp(-4000.0 * x);
  out.writeln("k_inf =", kinf, " TST =", tst, " ratio =", kinf / tst, " grid factor =", x / (1.0 - std::exp(-x)));
}
