#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace par = pluss::subsp::natsci::biology::population::parasitoid;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto m = pluss::make_series({0.5, 0.2, -0.1, 0.9}).reshape({2, 2});
  const auto map = [&](const pluss::Series &x) { return x.unsqueeze(-2).matmul(m.transpose(0, 1)).squeeze(-2); };
  const auto j = par::jacobian(map, pluss::make_series({1.0, 2.0}));
  out.writeln("row 0 =", j.select(0, 0).items<double>(), " row 1 =", j.select(0, 1).items<double>());
}
