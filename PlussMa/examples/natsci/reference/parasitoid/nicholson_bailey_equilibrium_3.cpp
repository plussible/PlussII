#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto like = pluss::make_series({0.0}).sum();
  for (double lambda : {1.1, 2.0, 5.0}) {
    const auto eq = par::nicholson_bailey_equilibrium(lambda, 0.05, 1.0, like);
    const auto map = [&](const pluss::Series &x) { return par::nicholson_bailey(x, lambda, 0.05, 1.0); };
    out.writeln("lambda =", lambda, " spectral radius =", par::spectral_radius(par::jacobian(map, eq)).item<double>());
  }
}
