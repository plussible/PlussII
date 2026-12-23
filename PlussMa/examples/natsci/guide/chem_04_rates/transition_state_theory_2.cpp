#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace rate = chemistry::rate_theory;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // collision theory: the rate constant (m^3 / (mol s)) of a bimolecular reaction, cross-section 0.4 nm^2, reduced mass 3e-26 kg, activation energy 50 kJ/mol, at four temperatures
  const auto temperature = vec({300.0, 400.0, 500.0, 700.0});
  out.writeln("temperature (K)                  ", flat(temperature));
  out.writeln("rate constant (m^3/mol/s)        ", flat(rate::collision_rate(0.4e-18, 3.0e-26, 50000.0, temperature)));
  out.writeln("with steric factor 0.1           ", flat(rate::collision_rate(0.4e-18, 3.0e-26, 50000.0, temperature, 0.1)));
}
