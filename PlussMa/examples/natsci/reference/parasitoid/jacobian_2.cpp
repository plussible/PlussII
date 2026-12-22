#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const double lambda = 2.0, a = 0.05, c = 1.0;
  const auto eq = par::nicholson_bailey_equilibrium(lambda, a, c, pluss::make_series({0.0}).sum());
  const auto map = [&](const pluss::Series &x) { return par::nicholson_bailey(x, lambda, a, c); };
  const auto j = par::jacobian(map, eq);
  const double hstar = eq.items<double>()[0];
  const auto exact = pluss::make_series({1.0, -a * hstar / 1.0, c * (1.0 - 1.0 / lambda), c * a * hstar / lambda}).reshape({2, 2});
  out.writeln("largest difference from the closed form =", j.sub(exact).abs().amax().item<double>());
}
