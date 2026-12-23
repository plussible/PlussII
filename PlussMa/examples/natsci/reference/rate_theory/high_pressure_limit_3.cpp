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

  const auto rho_r = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 659, 773}, 24000);
  const auto rho_t = rt::beyer_swinehart({153, 197, 241, 289, 337, 401, 463, 557, 773}, 24000);
  const auto t = pluss::series::make({400.0, 600.0, 800.0, 1000.0});
  const auto k = rt::high_pressure_limit(rt::rrkm(rho_r, rho_t, 4000, t));
  const auto qr = rt::vibrational(pluss::series::make({{153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 659.0, 773.0}}), t);
  const auto qt = rt::vibrational(pluss::series::make({{153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 773.0}, {153.0, 197.0, 241.0, 289.0, 337.0, 401.0, 463.0, 557.0, 773.0}}), t);
  const auto tst = qt.div(qr).mul(t.mul(-1.0).reciprocal().mul(4000.0 * hc / kb).exp()).mul(t.mul(kb / planck));
  out.writeln("k_inf =", flat(k));
  out.writeln("k_inf / TST =", flat(k.div(tst)), " grid factors =", flat(t.reciprocal().mul(hc / kb).div(t.reciprocal().mul(-hc / kb).exp().neg().add(1.0))));
}
