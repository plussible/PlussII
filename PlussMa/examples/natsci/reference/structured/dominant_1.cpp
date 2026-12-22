#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const auto m = pluss::make_series({0.0, 2.0, 0.5, 0.0}).reshape({2, 2});
  const auto e = st::dominant(m);
  out.writeln("lambda    =", e.lambda.item<double>());
  out.writeln("right     =", e.right.items<double>());
  out.writeln("left      =", e.left.items<double>());
  out.writeln("converged =", e.converged);
}
