#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace delay = pluss::subsp::natsci::biology::population::delay;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // r = 1, K = 10: the growth rate of N(t) when the delayed density equals the present one.
  const auto n = pluss::make_series({2.0, 5.0, 10.0});
  out.writeln("N = N_delayed =", n.items<double>());
  out.writeln("rate          =", delay::hutchinson_rate(n, n, 1.0, 10.0).items<double>());
}
