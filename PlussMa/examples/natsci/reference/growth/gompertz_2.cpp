#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto t = pluss::make_series({0.5, 1.0, 2.0, 4.0, 8.0});
  const auto n0 = t.mul(0.0).add(1.0);
  out.writeln("t        =", t.items<double>());
  out.writeln("Gompertz =", growth::gompertz(n0, 0.7, 10.0, t).items<double>());
  out.writeln("logistic =", growth::logistic(n0, 0.7, 10.0, t).items<double>());
}
