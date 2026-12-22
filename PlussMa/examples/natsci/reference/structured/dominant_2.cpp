#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3});
  const auto m = st::leslie(fertility, survival);
  const auto e = st::dominant(m);
  const auto residual = m.matmul(e.right.unsqueeze(-1)).squeeze(-1).sub(e.right.mul(e.lambda));
  out.writeln("lambda        =", e.lambda.item<double>());
  out.writeln("stable stages =", e.right.items<double>());
  out.writeln("repro. values =", e.left.items<double>());
  out.print_defaults(PrintOptions{}.sci(1));
  out.writeln("|M v - lambda v| =", residual.abs().amax().item<double>());
}
