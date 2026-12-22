#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto l = age::survivorship(ages, grid);
  out.writeln("l at ages 1, 2, 3 =", pluss::series::pile({l.select(0, 10), l.select(0, 20), l.select(0, 30)}, 0).items<double>());
  out.writeln("exact             =", pluss::make_series({1.0, 2.0, 3.0}).square().mul(-0.5).exp().items<double>());
}
