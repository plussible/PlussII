#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto l = pluss::make_series({1.5, 1.5, 1.5});
  out.writeln("force =", mus::passive_force_length(l, pluss::make_series({0.4, 0.5, 0.6})).items<double>());
}
