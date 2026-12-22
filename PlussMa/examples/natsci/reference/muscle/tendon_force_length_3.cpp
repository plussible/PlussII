#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto l = pluss::make_series({1.05, 1.05, 1.05});
  out.writeln("force =", mus::tendon_force_length(l, pluss::make_series({0.03, 0.049, 0.08})).items<double>());
}
