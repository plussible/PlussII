#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace enzymes = natsci::biology::systems::enzymes;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static enzymes::Step step(int from, int to, double k, int species = -1, double sign = 0.0) { enzymes::Step s; s.from = from; s.to = to; s.k = k; s.species = species; s.product_sign = sign; return s; }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // a tetrameric allosteric enzyme (m = 4 sites): active form binds substrate with K_A = 0.5, the inactive form with K_I = 20, and the
  // inactive form is favoured without substrate by beta eps = 2 kT. The velocity is that of the sites that are occupied in the active form
  const auto c = vec({0.01, 0.1, 0.3, 1.0, 3.0, 10.0, 100.0});
  out.writeln("substrate      ", c);
  out.writeln("active fraction", enzymes::mwc_active_probability(c, 4, 0.5, 20.0, -2.0));
  out.writeln("velocity (Vmax = 1) ", enzymes::mwc_enzyme_velocity(c, 4, 1.0, 0.5, 20.0, -2.0));
  const auto ch = enzymes::mwc_characteristics(4, vec({0.5}), vec({20.0}), vec({-2.0}));
  out.writeln("leakiness ", (ch.leakiness).reshape({-1}).select(0, 0).item<double>(), ", maximum ", (ch.maximum).reshape({-1}).select(0, 0).item<double>(), ", EC50 ", (ch.ec50).reshape({-1}).select(0, 0).item<double>(), ", effective Hill coefficient ", (ch.hill).reshape({-1}).select(0, 0).item<double>());
  // no difference between the two forms: no cooperativity
  const auto flatc = enzymes::mwc_characteristics(4, vec({0.5}), vec({0.5}), vec({-2.0}));
  (void)flatc;
}
