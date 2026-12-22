#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto a = pluss::make_series({0.0, 2.0, 0.5, 0.5}).reshape({2, 2});
  const auto mask = pluss::make_series({0.0, 1.0, 0.0, 0.0}).reshape({2, 2});
  out.writeln("R0 =", demo::net_reproductive_rate(a, mask).item<double>(), " exact 2");
}
