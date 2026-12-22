#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(2));
  const double sigma_k = 1.0;
  const auto sigma_a = pluss::make_series({2.0});
  const auto carrying = [&](const pluss::Series &x) { return x.square().div(2.0 * sigma_k * sigma_k).neg().exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    const auto alpha = mutant.sub(resident).square().div(sigma_a.square().mul(2.0)).neg().exp();
    return alpha.mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto c = com::classify(fitness, pluss::make_series({0.8}));
  out.writeln("convergence stable =", c.convergence_stable.items<bool>(), " evolutionarily stable =", c.evolutionarily_stable.items<bool>());
}
