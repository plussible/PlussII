#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::make_series({0.9, 0.1, 0.1, 0.9,   0.7, 0.3, 0.3, 0.7,   0.55, 0.45, 0.45, 0.55}).reshape({3, 2, 2});
  out.writeln("damping ratios =", demo::damping_ratio(a).items<double>());
}
