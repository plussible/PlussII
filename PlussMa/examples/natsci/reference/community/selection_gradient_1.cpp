#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double sigma_k = 1.0;
  const auto sigma_a = pluss::make_series({0.5});
  const auto carrying = [&](const pluss::Series &x) { return x.square().div(2.0 * sigma_k * sigma_k).neg().exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    const auto alpha = mutant.sub(resident).square().div(sigma_a.square().mul(2.0)).neg().exp();
    return alpha.mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto x = pluss::make_series({-1.0, -0.5, 0.0, 0.5, 1.0});
  out.writeln("x        =", x.items<double>());
  out.writeln("gradient =", com::selection_gradient(fitness, x).items<double>());
  out.writeln("-x / sk^2 =", x.neg().div(sigma_k * sigma_k).items<double>());
}
