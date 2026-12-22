#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0,  0.0, 0.8, 1.5, 0.5,  0.0, 2.0, 3.0, 1.5}).reshape({3, 4});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3,  0.6, 0.5, 0.3,  0.6, 0.5, 0.3}).reshape({3, 3});
  const auto m = st::leslie(fertility, survival);
  const auto e = st::dominant(m);
  out.writeln("lambda =", e.lambda.items<double>(), " converged =", e.converged, " iterations =", e.iterations);
  const auto early = st::dominant(m, 1);
  out.writeln("with one iteration: converged =", early.converged);
}
