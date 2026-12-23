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
  out.print_defaults(PrintOptions{}.fixed(5));
  const auto e = pluss::series::make({0.0, 10000.0, 30000.0, 40000.0, 50000.0, 70000.0});
  const auto v = pluss::series::full({6}, 40000.0, f64);
  const auto t = rt::eckart_transmission(e, v, v, pluss::series::full({6}, 1000.0, f64));
  const double hnu = hc * 1000.0 * avogadro;
  out.writeln("T =", flat(t));
  out.writeln("parabolic =", flat(e.sub(40000.0).mul(-2.0 * std::numbers::pi / hnu).exp().add(1.0).reciprocal()));
}
