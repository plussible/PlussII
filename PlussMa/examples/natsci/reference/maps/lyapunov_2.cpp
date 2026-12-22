#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto r0 = pluss::make_series({1.5, 2.0, 4.0});
  const auto f = [&](const pluss::Series &x) { return maps::beverton_holt(x, r0, 1.0); };
  const auto df = [&](const pluss::Series &x) { return maps::beverton_holt_derivative(x, r0, 1.0); };
  const auto lam = maps::lyapunov(f, df, r0.mul(0.0).add(0.2), 500, 500);
  out.writeln("R0     =", r0.items<double>());
  out.writeln("lambda =", lam.items<double>());
  out.writeln("-ln R0 =", r0.log().neg().items<double>());
}
