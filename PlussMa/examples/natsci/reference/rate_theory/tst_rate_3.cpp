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
  const auto t = pluss::series::make({250.0, 350.0});
  const auto q = pluss::series::ones({2}, f64);
  const auto e0 = pluss::series::full({2}, 50000.0, f64);
  const auto kappa = rt::wigner(pluss::series::full({2}, 1200.0, f64), t);
  out.writeln("kappa =", flat(kappa), " k =", flat(rt::tst_rate(q, q, e0, t, kappa)), " k / k(kappa = 1) =", flat(rt::tst_rate(q, q, e0, t, kappa).div(rt::tst_rate(q, q, e0, t))));
}
