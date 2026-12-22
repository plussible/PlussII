#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto carrying = [](const pluss::Series &x) { return x.sub(1.0).square().mul(-0.5).exp(); };
  const auto fitness = [&](const pluss::Series &mutant, const pluss::Series &resident) {
    return mutant.sub(resident).square().mul(-0.5 / 0.25).exp().mul(carrying(resident)).div(carrying(mutant)).neg().add(1.0);
  };
  const auto x = com::singular_strategy(fitness, pluss::make_series({0.3}));
  const auto c = com::classify(fitness, x);
  out.writeln("x* =", x.items<double>(), " branching =", c.branching.items<bool>());
}
