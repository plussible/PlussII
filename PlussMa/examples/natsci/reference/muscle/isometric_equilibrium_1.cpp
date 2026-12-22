#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const mus::Params p;
  const auto e = mus::isometric_equilibrium(pluss::make_series({1.0}), pluss::make_series({0.3}), p);
  const auto fibre = e.norm_fiber_length;
  out.writeln("force =", e.force.items<double>(), " fibre length =", fibre.items<double>(), " tendon length =", e.tendon_length.items<double>());
  out.writeln("fibre force =", mus::active_force_length(fibre).add(mus::passive_force_length(fibre)).mul(1000.0).items<double>(), " residual =", e.residual.items<double>());
}
