#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto f = [](const pluss::Series &x) { return maps::logistic(x, 3.2); };
  const auto orbit = maps::attractor(f, pluss::make_series({0.3}), 10, 64);
  const std::vector<std::pair<const char *, double>> tolerances = {{"1e-1", 1e-1}, {"1e-2", 1e-2}, {"1e-3", 1e-3}, {"1e-9", 1e-9}};
  for (const auto &[label, tol] : tolerances)
    out.writeln("tol =", label, " period =", maps::detect_period(orbit, 8, tol).items<double>());
}
