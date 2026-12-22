#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const auto n0 = pluss::make_series({10.0, 10.0, 10.0});
  const auto r = pluss::make_series({-0.2, 0.0, 0.2});
  out.writeln("r      =", r.items<double>());
  out.writeln("n(5)   =", growth::exponential(n0, r, 5.0).items<double>());
}
