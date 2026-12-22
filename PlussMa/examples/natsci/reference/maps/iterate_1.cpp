#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 2.8); };
  const auto x0 = pluss::make_series({0.1, 0.5, 0.9});
  out.writeln("x0        =", x0.items<double>());
  out.writeln("x(200)    =", maps::iterate(f, x0, 200).items<double>());
  out.writeln("1 - 1 / r =", 1.0 - 1.0 / 2.8);
}
