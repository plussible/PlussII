#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 4.0); };
  const auto df = [](const pluss::Series &x) { return maps::logistic_derivative(x, 4.0); };
  const auto x0 = pluss::make_series({0.3123});
  for (std::int64_t steps : {100, 1000, 10000, 100000})
    out.writeln("steps =", steps, " lambda =", maps::lyapunov(f, df, x0, 1000, steps).items<double>());
  out.writeln("ln 2 =", std::log(2.0));
}
