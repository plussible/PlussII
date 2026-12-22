#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto p = pluss::make_series({0.299, 0.4, 0.301});
  out.writeln("100 iterations    =", bd::ultimate_extinction(p, 100).item<double>());
  out.writeln("converged         =", bd::ultimate_extinction(p).item<double>());
  out.writeln("exact (299 / 301) =", 299.0 / 301.0);
}
