#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  for (double k : {0.5, 50.0}) {
    const auto at = par::negative_binomial_equilibrium(2.0, 0.05, 1.0, k, pluss::make_series({0.0}).sum());
    auto x = at.mul(1.001);
    for (int t = 0; t < 40; ++t)
      x = par::negative_binomial(x, 2.0, 0.05, 1.0, k);
    out.writeln("k =", k, " relative distance from equilibrium after 40 generations =", x.sub(at).square().sum().sqrt().div(at.square().sum().sqrt()).item<double>());
  }
}
