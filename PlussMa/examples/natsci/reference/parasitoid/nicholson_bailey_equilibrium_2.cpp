#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto lambda = pluss::make_series({1.5, 2.0, 4.0});
  const auto eq = par::nicholson_bailey_equilibrium(lambda, 0.05, 1.0, lambda);
  out.writeln("shape =", eq.sizes());
  out.writeln("parasitoids =", eq.select(1, 1).items<double>(), " exact", lambda.log().div(0.05).items<double>());
}
