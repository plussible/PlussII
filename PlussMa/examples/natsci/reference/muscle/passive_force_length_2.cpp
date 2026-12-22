#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto l = pluss::make_series({1.2, 1.4, 1.6});
  out.writeln("default =", mus::passive_force_length(l).items<double>());
  out.writeln("stiffer =", mus::passive_force_length(l, 0.4).items<double>());
}
