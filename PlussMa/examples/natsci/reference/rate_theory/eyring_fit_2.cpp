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
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto t = pluss::series::make({280.0, 290.0, 300.0, 310.0, 320.0, 330.0, 340.0});
  const auto k = rt::eyring_rate(t.mul(30.0).add(60000.0), t).mul(pluss::series::make({1.03, 0.97, 1.02, 0.96, 1.04, 0.98, 1.01}));
  const auto fit = rt::eyring_fit(t, k);
  out.writeln("dH =", fit.enthalpy.item<double>(), "+-", fit.enthalpy_error.item<double>(), " dS =", fit.entropy.item<double>(), "+-", fit.entropy_error.item<double>());
}
