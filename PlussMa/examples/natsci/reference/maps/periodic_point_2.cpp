#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto df = [](const pluss::Series &x) { return maps::logistic_derivative(x, 3.2); };
  const auto c = maps::periodic_point(f, df, pluss::make_series({0.8}), 2);
  out.writeln("point 1    =", c.point.items<double>());
  out.writeln("point 2    =", f(c.point).items<double>());
  out.writeln("multiplier =", c.multiplier.items<double>(), " exact", 4.0 + 2.0 * 3.2 - 3.2 * 3.2);
}
