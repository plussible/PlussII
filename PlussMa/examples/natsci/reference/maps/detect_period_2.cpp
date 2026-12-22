#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const auto r = pluss::make_series({2.8, 3.2, 3.5, 3.55, 3.9});
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto orbit = maps::attractor(f, r.mul(0.0).add(0.3), 5000, 64);
  out.writeln("r      =", r.items<double>());
  out.writeln("period =", maps::detect_period(orbit, 16, 1e-6).items<double>());
}
