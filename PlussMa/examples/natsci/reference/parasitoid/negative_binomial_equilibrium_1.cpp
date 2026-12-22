#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto eq = par::negative_binomial_equilibrium(2.0, 0.05, 1.0, 0.8, pluss::make_series({0.0}).sum());
  out.writeln("equilibrium =", eq.items<double>());
  out.writeln("one step    =", par::negative_binomial(eq, 2.0, 0.05, 1.0, 0.8).items<double>());
}
