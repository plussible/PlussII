#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto n = pluss::series::pile({ages.neg().exp(), ages.neg().exp().mul(2.0)}, 0);
  out.writeln("shape =", n.sizes());
  out.writeln("totals =", age::total(n, grid).items<double>());
}
