#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({0.5, 5.0, 20.0});
  out.writeln("n0   =", n0.items<double>());
  out.writeln("n(3) =", growth::logistic(n0, 0.7, 10.0, 3.0).items<double>());
  out.writeln("n(40) =", growth::logistic(n0, 0.7, 10.0, 40.0).items<double>());
}
