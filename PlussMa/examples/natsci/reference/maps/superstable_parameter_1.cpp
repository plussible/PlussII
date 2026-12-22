#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace maps = pluss::subsp::natsci::biology::population::maps;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10));
  const auto map = [](const pluss::Series &x, const pluss::Series &r) { return maps::logistic(x, r); };
  const auto guess = pluss::make_series({1.9, 3.2, 3.5});
  out.writeln("period 1 =", maps::superstable_parameter(map, 0.5, 1, guess.slice(0, 0, 1, 1)).items<double>(), " exact 2");
  out.writeln("period 2 =", maps::superstable_parameter(map, 0.5, 2, guess.slice(0, 1, 2, 1)).items<double>(), " exact", 1.0 + std::sqrt(5.0));
  out.writeln("period 4 =", maps::superstable_parameter(map, 0.5, 4, guess.slice(0, 2, 3, 1)).items<double>());
}
