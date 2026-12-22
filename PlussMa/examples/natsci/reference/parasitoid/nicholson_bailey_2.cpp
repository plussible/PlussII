#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto eq = par::nicholson_bailey_equilibrium(2.0, 0.05, 1.0, pluss::make_series({0.0}).sum());
  auto x = eq.mul(1.01);
  for (int t = 0; t <= 12; ++t) {
    if (t % 3 == 0)
      out.writeln("generation", t, " distance from equilibrium =", x.sub(eq).square().sum().sqrt().item<double>());
    x = par::nicholson_bailey(x, 2.0, 0.05, 1.0);
  }
}
