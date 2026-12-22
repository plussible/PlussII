#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto l = pluss::make_series({1.4, 1.4, 1.4});
  out.writeln("width scale 0.8, 1, 1.5 =", mus::active_force_length(l, pluss::make_series({0.8, 1.0, 1.5})).items<double>());
}
