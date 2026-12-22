#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace growth = pluss::subsp::natsci::biology::population::growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const double r = -0.1;
  const double half_life = std::log(2.0) / -r;
  const auto n = growth::exponential(pluss::make_series({80.0}), r, half_life);
  out.writeln("half-life =", half_life);
  out.writeln("n at the half-life =", n.items<double>(), " (half of 80)");
}
