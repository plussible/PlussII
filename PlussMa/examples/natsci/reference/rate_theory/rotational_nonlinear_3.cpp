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
  const auto t = pluss::series::make({150.0, 300.0, 600.0});
  const auto q = rt::rotational_nonlinear(27.88, 14.51, 9.28, 2.0, t);
  out.writeln("q =", flat(q), " ratios =", flat(q.slice(0, 1, 3, 1).div(q.slice(0, 0, 2, 1))), " (2^1.5 = 2.828)");
  out.writeln("with sigma = 4 =", flat(rt::rotational_nonlinear(27.88, 14.51, 9.28, 4.0, t)));
}
