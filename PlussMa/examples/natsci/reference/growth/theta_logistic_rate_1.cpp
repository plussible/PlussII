#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n = pluss::make_series({1.0, 2.5, 5.0, 7.5, 10.0});
  out.writeln("n    =", n.items<double>());
  out.writeln("rate =", growth::theta_logistic_rate(n, 0.7, 10.0, 1.0).items<double>());
  out.writeln("r n (1 - n/K) =", n.mul(0.7).mul(n.div(10.0).neg().add(1.0)).items<double>());
}
