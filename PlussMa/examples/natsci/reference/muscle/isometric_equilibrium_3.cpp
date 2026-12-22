#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace ml = pluss::subsp::natsci::biology::biomechanics::millard;
  mus::Params p{.pennation_at_optimal = 0.3};
  p.curves = ml::curves();
  const auto e = mus::isometric_equilibrium(pluss::make_series({0.8}), pluss::make_series({0.3}), p);
  out.writeln("force =", e.force.items<double>(), " normalised tendon force =", e.norm_tendon_force.items<double>(), " fibre length =", e.norm_fiber_length.items<double>());
}
