#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace dynamics = biology::dynamics;
namespace systems = biology::systems;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }
namespace folding = biology::biophysics::protein_folding;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // temperatures are in kelvin: 25 typed as degrees Celsius gives an absurd thermal energy
  out.writeln("RT in kcal/mol at 298.15 K and at 25 (Celsius by mistake): ", std::vector<double>{(0.0019872 * 298.15), (0.0019872 * 25.0)});
  // the m-value has the units kcal/mol per molar, and a negative one turns the transition upside down
  const double rt = (0.0019872 * 298.15);
  out.writeln("fraction unfolded at 0, 3, 6 M with m = 2:  ", flat(folding::two_state_fraction_unfolded(vec({0.0, 3.0, 6.0}), 2.0, 3.0, rt)));
  out.writeln("fraction unfolded at 0, 3, 6 M with m = -2: ", flat(folding::two_state_fraction_unfolded(vec({0.0, 3.0, 6.0}), -2.0, 3.0, rt)));
  // the thermal curve is only defined for positive temperatures and a positive melting temperature
  folding::Thermal p; p.dh_m = 100.0; p.tm = 340.0; p.dcp = 1.5;
  try { out.writeln("dG at 0 K: ", flat(folding::thermal_gibbs(vec({0.0}), p))); }
  catch (const pluss::Error &e) { out.writeln("dG at 0 K: ", e.message()); }
  // the fraction unfolded is not the signal: a signal needs its baselines
  out.writeln("signal at the midpoint without baselines (native 1, unfolded 0): ", flat(folding::two_state_signal(vec({3.0}), 1.0, 0.0, 0.0, 0.0, 2.0, 3.0, rt)));
}
