#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto a = maps::attractor(f, pluss::make_series({0.3}), 500, 8);
  out.writeln("shape =", a.sizes());
  out.writeln("states =", a.select(0, 0).items<double>());
}
