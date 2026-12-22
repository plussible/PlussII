#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto theta = pluss::make_series({0.25, 0.5, 1.0, 2.0, 4.0});
  const auto n = theta.mul(0.0).add(5.0);
  out.writeln("theta =", theta.items<double>());
  out.writeln("rate  =", growth::theta_logistic_rate(n, 0.7, 10.0, theta).items<double>(), " (r n = 3.5)");
}
