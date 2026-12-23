#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;
namespace crystallization = chemistry::crystallization;

static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a salt crystal growing from solution at 298 K: interfacial energy 0.03 J/m^2, molecular volume 3e-29 m^3
  const double gamma = 0.03, molecular_volume = 3.0e-29, temperature = 298.0;
  const auto supersaturation = vec({1.5, 2.0, 4.0, 8.0});   // concentration divided by the saturation concentration
  out.writeln("supersaturation S               ", flat(supersaturation));
  out.writeln("critical radius (nm)            ", flat(crystallization::critical_radius(supersaturation, gamma, molecular_volume, temperature).mul(1e9)));
  out.writeln("nucleation barrier (units kT)   ", flat(crystallization::nucleation_barrier(supersaturation, gamma, molecular_volume, temperature).div(1.380649e-23 * temperature)));
  out.writeln("log10 nucleation rate (prefactor 1e30) ", flat(crystallization::nucleation_rate(supersaturation, 1.0e30, gamma, molecular_volume, temperature).log10()));

  // how fast the solid forms once nucleated: Avrami (JMAK) kinetics with exponent 3
  const auto time = vec({1.0, 2.0, 3.0, 4.0, 5.0, 6.0});
  const auto fraction = crystallization::jmak_fraction(time, 0.02, 3.0);
  out.writeln("time                  ", flat(time));
  out.writeln("fraction crystallised ", flat(fraction));
  const auto fit = crystallization::avrami_fit(time, fraction);
  out.writeln("recovered exponent n = ", flat(fit.exponent), ", rate constant k = ", flat(fit.rate));
}
