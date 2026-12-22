#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto df = [](const pluss::Series &x) { return maps::logistic_derivative(x, 3.2); };
  const auto c = maps::periodic_point(f, df, pluss::make_series({0.4}), 2, 1e-13, 2);
  out.writeln("converged after 2 iterations =", c.converged);
  try {
    maps::periodic_point(f, df, pluss::make_series({0.4}), 0);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
