#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto l = age::survivorship(ages.mul(0.0).add(0.2), grid);
  const auto at = pluss::make_series({0.0, 10.0, 50.0, 100.0});
  out.writeln("l at nodes 0, 10, 50, 100 =", pluss::series::pile({l.select(0, 0), l.select(0, 10), l.select(0, 50), l.select(0, 100)}, 0).items<double>());
  out.writeln("exact                     =", at.mul(0.1 * -0.2).exp().items<double>());
}
