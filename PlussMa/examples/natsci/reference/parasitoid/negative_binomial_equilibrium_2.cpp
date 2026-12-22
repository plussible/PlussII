#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto like = pluss::make_series({0.0}).sum();
  out.writeln("Nicholson-Bailey =", par::nicholson_bailey_equilibrium(2.0, 0.05, 1.0, like).items<double>());
  for (double k : {1.0, 10.0, 1000.0})
    out.writeln("k =", k, " =", par::negative_binomial_equilibrium(2.0, 0.05, 1.0, k, like).items<double>());
}
