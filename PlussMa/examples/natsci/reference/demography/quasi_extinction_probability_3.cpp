#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto paths = pluss::make_series({5.0, 6.0, 7.0,   8.0, 9.0, 10.0}).reshape({2, 3});
  out.writeln("risk =", demo::quasi_extinction_probability(paths, 100.0).items<double>());
}
