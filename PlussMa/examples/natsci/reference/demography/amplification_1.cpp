#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::make_series({0.1, 5.0, 0.0, 0.9}).reshape({2, 2});
  const auto amp = demo::amplification(a, 60);
  out.writeln("first-step amplification =", amp.first_step.item<double>());
  out.writeln("maximum amplification    =", amp.maximum.item<double>(), " at step", amp.time_of_maximum.item<double>());
}
