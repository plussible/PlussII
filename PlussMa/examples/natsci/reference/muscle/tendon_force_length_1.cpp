#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto l = pluss::make_series({1.0, 1.02, 1.035, 1.049, 1.07});
  out.writeln("length =", l.items<double>());
  out.writeln("force  =", mus::tendon_force_length(l).items<double>());
}
