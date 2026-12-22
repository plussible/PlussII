#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto map = [](const pluss::Series &x, const pluss::Series &r) { return maps::logistic(x, r); };
  const auto r = maps::superstable_parameter(map, 0.5, 3, pluss::make_series({3.83}));
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto df = [&](const pluss::Series &x) { return maps::logistic_derivative(x, r); };
  const auto c = maps::periodic_point(f, df, pluss::make_series({0.5}), 3);
  out.writeln("r          =", r.items<double>());
  out.print_defaults(PrintOptions{}.sci(2));
  out.writeln("multiplier =", c.multiplier.items<double>());
}
