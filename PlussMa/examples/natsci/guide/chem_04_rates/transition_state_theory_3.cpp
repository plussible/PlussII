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
  // measured rate constants at five temperatures (a barrier of 70 kJ/mol with an entropy of activation of -40 J/mol/K), analysed with the Eyring plot
  const auto temperature = vec({290.0, 300.0, 310.0, 320.0, 330.0});
  const auto dg = temperature.mul(-1.0).mul(-40.0).add(70000.0);   // dG = dH - T dS
  const auto k = rate::eyring_rate(dg, temperature);
  out.writeln("rate constants (1/s)             ", flat(k));
  const auto fit = rate::eyring_fit(temperature, k);
  out.writeln("activation enthalpy (kJ/mol)     = ", flat(fit.enthalpy.div(1000.0)));
  out.writeln("activation entropy (J/mol/K)     = ", flat(fit.entropy));
  out.writeln("standard errors                  = ", flat(fit.enthalpy_error), " and ", flat(fit.entropy_error));
  // a transmission coefficient kappa of 0.5 halves every rate constant
  out.writeln("with kappa = 0.5                 ", flat(rate::eyring_rate(dg, temperature, 0.5)));
}
