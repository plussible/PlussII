#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto state = pluss::make_series({100.0, 10.0});
  out.writeln("Nicholson-Bailey =", par::nicholson_bailey(state, 2.0, 0.05, 1.0).items<double>());
  for (double k : {1.0, 10.0, 100.0, 10000.0})
    out.writeln("k =", k, " =", par::negative_binomial(state, 2.0, 0.05, 1.0, k).items<double>());
}
