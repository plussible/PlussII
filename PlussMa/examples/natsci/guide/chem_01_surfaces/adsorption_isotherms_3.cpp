#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

namespace surface = chemistry::surface;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // temperature changes how much sticks: for a given coverage, the pressure needed rises with temperature (heat of adsorption 30 kJ/mol)
  const auto theta = vec({0.5, 0.5, 0.5});
  const auto temperature = vec({250.0, 300.0, 350.0});
  out.writeln("temperature (K)                      ", flat(temperature));
  out.writeln("pressure for half coverage           ", flat(surface::langmuir_pressure(theta, temperature, 1.0e-6, 30000.0)));
  // the Sips isotherm (a Langmuir-Freundlich hybrid with maximum uptake qm and heterogeneity n)
  const auto p = vec({0.1, 1.0, 10.0});
  out.writeln("Sips (qm = 2, K = 1, n = 2)           ", flat(surface::sips(p, 2.0, 1.0, 2.0)));
}
