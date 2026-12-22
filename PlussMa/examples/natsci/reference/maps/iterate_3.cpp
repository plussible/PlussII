#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto r = pluss::make_series({2.8, 3.2, 3.5, 3.9});
  const auto f = [&](const pluss::Series &x) { return maps::logistic(x, r); };
  const auto x0 = r.mul(0.0).add(0.3);
  const auto a = maps::iterate(f, x0, 1000);
  out.writeln("r        =", r.items<double>());
  out.writeln("x(1000)  =", a.items<double>());
  out.writeln("x(1001)  =", f(a).items<double>());
}
