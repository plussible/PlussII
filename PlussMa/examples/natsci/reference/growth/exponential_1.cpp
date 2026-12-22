#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const auto n0 = pluss::make_series({100.0});
  const auto t = pluss::make_series({0.0, 1.0, 2.0, 3.0});
  out.writeln("t =", t.items<double>());
  out.writeln("n =", growth::exponential(n0.mul(t.mul(0.0).add(1.0)), std::log(2.0), t).items<double>());
}
