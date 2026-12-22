#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace st = pluss::subsp::natsci::biology::population::structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto fertility = pluss::make_series({0.0, 1.2, 2.5, 1.0});
  const auto survival = pluss::make_series({0.6, 0.5, 0.3});
  const auto m = st::leslie(fertility, survival);
  const auto n0 = pluss::make_series({100.0, 0.0, 0.0, 0.0});
  const auto lambda = st::dominant(m).lambda;
  for (int steps : {0, 1, 5, 20, 40}) {
    const auto total = st::project(m, n0, steps).sum();
    const auto next = st::project(m, n0, steps + 1).sum();
    out.writeln("steps =", steps, " total =", total.item<double>(), " growth =", next.div(total).item<double>());
  }
  out.writeln("lambda =", lambda.item<double>());
}
