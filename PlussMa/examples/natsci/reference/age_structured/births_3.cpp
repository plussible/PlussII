#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto n = ages.neg().exp();
  const auto level = pluss::make_series({0.25, 0.5, 1.0}).reshape({3, 1});
  out.writeln("births =", age::births(n, ages.mul(0.0).add(1.0).mul(level), grid).items<double>());
}
