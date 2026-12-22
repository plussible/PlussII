#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace mus = pluss::subsp::natsci::biology::biomechanics::muscle;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto l = pluss::make_series({0.8, 1.0, 1.3, 1.6});
  out.writeln("length  =", l.items<double>());
  out.writeln("passive =", mus::passive_force_length(l).items<double>());
}
