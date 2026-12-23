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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto a = rt::beyer_swinehart({300, 500, 700}, 2000);
  const auto b = rt::beyer_swinehart({300, 500, 700}, 2000, pluss::Config{}.with_dtype(pluss::ScalarType::Float32));
  out.writeln("dtype =", b.scalar_type() == pluss::ScalarType::Float32 ? "Float32" : "other", " largest difference =", flat(a.sub(b.to(f64)).abs().amax())[0]);
}
