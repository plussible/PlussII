#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace com = pluss::subsp::natsci::biology::population::community;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const auto fitness = [](const pluss::Series &mutant, const pluss::Series &resident) {
    return mutant.sub(resident).square().mul(-0.5 / 0.25).exp().mul(resident.sub(1.0).square().mul(-0.5).exp()).div(mutant.sub(1.0).square().mul(-0.5).exp()).neg().add(1.0);
  };
  const auto x0 = pluss::make_series({-4.0});
  out.writeln("gradient with no iterations =", com::selection_gradient(fitness, com::singular_strategy(fitness, x0, 1e-10, 0)).items<double>());
  out.writeln("gradient after the default  =", com::selection_gradient(fitness, com::singular_strategy(fitness, x0)).items<double>());
}
