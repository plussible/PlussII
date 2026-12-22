#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  out.writeln("scaled   =", mus::active_force_length(pluss::make_series({1.5}), 2.0).items<double>());
  out.writeln("unscaled =", mus::active_force_length(pluss::make_series({1.25})).items<double>());
}
