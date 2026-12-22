#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto states = pluss::make_series({50.0, 5.0, 100.0, 10.0, 200.0, 20.0}).reshape({3, 2});
  const auto map = [&](const pluss::Series &x) { return par::nicholson_bailey(x, 2.0, 0.05, 1.0); };
  const auto j = par::jacobian(map, states);
  out.writeln("shape =", j.sizes());
  out.writeln("determinants =", j.select(1, 0).select(1, 0).mul(j.select(1, 1).select(1, 1)).sub(j.select(1, 0).select(1, 1).mul(j.select(1, 1).select(1, 0))).items<double>());
}
