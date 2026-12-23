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
  const auto t = pluss::series::make({300.0, 400.0, 500.0});
  const auto ratio = pluss::series::full({3}, -20.0 / gas, f64).exp();
  const auto k = rt::tst_rate(ratio, pluss::series::ones({3}, f64), pluss::series::full({3}, 70000.0, f64), t);
  const auto dg = t.mul(20.0).add(70000.0);
  out.writeln("tst_rate =", flat(k), " eyring_rate =", flat(rt::eyring_rate(dg, t)));
}
