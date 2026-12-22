#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  auto n = pluss::make_series({1.0, 4.0, 14.0});
  const double dt = 0.05;
  for (int step = 0; step < 400; ++step)
    n = n.add(growth::theta_logistic_rate(n, 0.7, 10.0, 2.0).mul(dt));
  out.writeln("n(20) =", n.items<double>(), " (K = 10)");
}
