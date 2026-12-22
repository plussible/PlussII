#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto orbit = maps::attractor(f, pluss::make_series({0.3}), 1000, 64);
  out.writeln("period =", maps::detect_period(orbit, 16, 1e-9).items<double>());
}
