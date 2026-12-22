#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto paths = pluss::make_series({5.0, 3.0, 1.0,   5.0, 2.0, 6.0,   5.0, 6.0, 7.0}).reshape({3, 3});
  out.writeln("risk by time =", demo::quasi_extinction_probability(paths, 2.0).items<double>());
}
