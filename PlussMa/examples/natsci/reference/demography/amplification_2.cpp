#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace demo = pluss::subsp::natsci::biology::population::demography;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto a = pluss::make_series({0.6, 0.2, 0.2, 0.5}).reshape({2, 2});
  const auto amp = demo::amplification(a, 20);
  out.writeln("first step =", amp.first_step.item<double>(), " maximum =", amp.maximum.item<double>());
}
