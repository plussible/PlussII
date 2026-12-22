#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const double sigma_k = 1.0;
  const auto sigma_a = pluss::make_series({0.5});
  const auto carrying = [&](const pluss::Series &x) { return x.square().div(2.0 * sigma_k * sigma_k).neg().exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    const auto alpha = mutant.sub(resident).square().div(sigma_a.square().mul(2.0)).neg().exp();
    return alpha.mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto x = pluss::make_series({0.5});
  for (double h : {1e-1, 1e-2, 1e-3, 1e-5})
    out.writeln("h =", h, " error =", com::selection_gradient(fitness, x, h).sub(x.neg()).abs().items<double>());
}
