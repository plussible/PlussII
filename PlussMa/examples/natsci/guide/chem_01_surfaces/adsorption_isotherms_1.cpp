#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace surface = chemistry::surface;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // fraction of surface sites covered by gas at pressures from 0.1 to 100 (units of 1/K)
  const auto pressure = vec({0.1, 1.0, 10.0, 100.0});
  out.writeln("pressure                    ", flat(pressure));
  out.writeln("Langmuir, K = 1             ", flat(surface::langmuir(pressure, 1.0)));
  out.writeln("Langmuir, molecule splits   ", flat(surface::langmuir_dissociative(pressure, 1.0)));
  out.writeln("Freundlich, K = 1, n = 2    ", flat(surface::freundlich(pressure, 1.0, 2.0)));

  // two gases competing for the same sites
  const auto both = vec({1.0, 1.0});
  out.writeln("two gases at pressure 1, K = 1 and 3: coverage of each = ", flat(surface::langmuir_competitive(both, vec({1.0, 3.0}))));

  // a measured nitrogen isotherm: relative pressure x and uptake q (mol/kg)
  const auto x = vec({0.05, 0.10, 0.15, 0.20, 0.25, 0.30});
  const auto q = surface::bet(x, 100.0).mul(2.0);   // synthetic data with a monolayer of 2 mol/kg and C = 100
  const auto fit = surface::bet_fit(x, q);
  out.writeln("BET fit: monolayer (mol/kg) = ", flat(fit.monolayer), ", C = ", flat(fit.c), ", R^2 = ", flat(fit.r_squared));
  out.writeln("specific surface area (m^2/kg) for N2 at 0.162 nm^2 = ", flat(surface::specific_surface_area(fit.monolayer, 0.162e-18)));
}
