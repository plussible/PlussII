#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.9); };
  const auto df = [](const pluss::Series &x) { return maps::logistic_derivative(x, 3.9); };
  const auto c = maps::periodic_point(f, df, pluss::make_series({0.6, 0.7, 0.8}), 1);
  out.writeln("point      =", c.point.items<double>(), " exact", 1.0 - 1.0 / 3.9);
  out.writeln("multiplier =", c.multiplier.items<double>(), " exact", 2.0 - 3.9);
}
