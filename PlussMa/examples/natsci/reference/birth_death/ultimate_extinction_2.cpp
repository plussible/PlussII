#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto p = pluss::make_series({0.4, 0.4, 0.2,  0.3, 0.4, 0.3,  0.25, 0.3, 0.45}).reshape({3, 3});
  out.writeln("mean offspring =", p.mul(pluss::make_series({0.0, 1.0, 2.0})).sum(-1, false).items<double>());
  out.writeln("extinction     =", bd::ultimate_extinction(p).items<double>());
}
