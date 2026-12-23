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
  out.print_defaults(PrintOptions{}.fixed(3));
  const auto t = pluss::series::make({280.0, 300.0, 320.0, 340.0});
  const auto k_si = rt::eyring_rate(t.mul(30.0).add(60000.0), t, 1.0, 2.0);
  const auto fit_si = rt::eyring_fit(t, k_si), fit_l = rt::eyring_fit(t, k_si.mul(1000.0));
  out.writeln("dS (m^3/mol/s) =", fit_si.entropy.item<double>(), " dS (L/mol/s) =", fit_l.entropy.item<double>(), " difference =", fit_l.entropy.item<double>() - fit_si.entropy.item<double>(), " R ln 1000 =", gas * std::log(1000.0));
}
