#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto f = [](const pluss::Series &x) { return maps::ricker(x, 1.8, 1.0); };
  const auto x0 = pluss::make_series({0.1});
  for (int steps : {0, 1, 2, 3, 5, 10, 50})
    out.writeln("steps =", steps, " x =", maps::iterate(f, x0, steps).items<double>());
}
