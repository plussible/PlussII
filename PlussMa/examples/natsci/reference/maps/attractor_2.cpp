#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto r = pluss::make_series({2.8, 3.2, 3.5, 3.9});
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto a = maps::attractor(f, r.mul(0.0).add(0.3), 1000, 8);
  for (int i = 0; i < 4; ++i)
    out.writeln("r =", r.select(0, i).item<double>(), " ", a.select(0, i).items<double>());
}
