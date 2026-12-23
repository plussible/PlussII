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

  // a methyl rotor: moment of inertia 5.3 u A^2, barrier 12 kJ/mol, three equivalent minima
  const double inertia = 5.3 * 1.66053906660e-27 * 1e-20, barrier = 12000.0 / avogadro, hbar = planck / (2.0 * std::numbers::pi);
  const auto levels = rt::hindered_rotor_levels(inertia, barrier, 3);
  const auto t = pluss::series::make({100.0, 200.0, 300.0, 500.0, 1000.0});
  out.writeln("Q per well =", flat(rt::hindered_rotor_partition(levels, t, 3)));
  out.writeln("free rotor / 3 =", flat(t.mul(kb * std::numbers::pi / (hbar * hbar / (2.0 * inertia))).sqrt().div(3.0)));
}
