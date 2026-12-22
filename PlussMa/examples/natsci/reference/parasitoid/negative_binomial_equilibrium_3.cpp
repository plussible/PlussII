#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto like = pluss::make_series({0.0}).sum();
  for (double k : {0.3, 0.7, 1.5, 5.0}) {
    const auto eq = par::negative_binomial_equilibrium(2.0, 0.05, 1.0, k, like);
    const auto map = [&](const pluss::Series &x) { return par::negative_binomial(x, 2.0, 0.05, 1.0, k); };
    out.writeln("k =", k, " spectral radius =", par::spectral_radius(par::jacobian(map, eq)).item<double>());
  }
}
