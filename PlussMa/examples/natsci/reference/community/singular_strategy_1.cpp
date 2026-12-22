#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto carrying = [](const pluss::Series &x) { return x.sub(1.0).square().mul(-0.5).exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    return mutant.sub(resident).square().mul(-0.5 / 0.25).exp().mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto x = com::singular_strategy(fitness, pluss::make_series({-2.0, 0.2, 3.0}));
  out.writeln("singular strategies =", x.items<double>());
  out.print_defaults(PrintOptions{}.sci(2));
  out.writeln("gradient there      =", com::selection_gradient(fitness, x).items<double>());
}
