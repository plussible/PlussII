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
  out.print_defaults(PrintOptions{}.fixed(1));
  const auto rho = rt::beyer_swinehart({100}, 1000);
  out.writeln("rho at 0, 100, 150, 900 =", rho.select(0, 0).reshape({-1}).select(0, 0), rho.select(0, 100).reshape({-1}).select(0, 0), rho.select(0, 150).reshape({-1}).select(0, 0), rho.select(0, 900).reshape({-1}).select(0, 0));
  out.writeln("non-empty bins =", rho.gt(0.0).to(f64).sum().reshape({-1}).select(0, 0));
}
