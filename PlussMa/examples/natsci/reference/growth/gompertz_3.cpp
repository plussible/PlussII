#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({20.0, 20.0, 20.0});
  const auto k = pluss::make_series({5.0, 10.0, 15.0});
  out.writeln("K     =", k.items<double>());
  out.writeln("n(10) =", growth::gompertz(n0, 0.7, k, 10.0).items<double>());
}
