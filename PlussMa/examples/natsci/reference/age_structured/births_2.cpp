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
  const auto beta = ages.ge(2.0).to(pluss::ScalarType::Float64).mul(0.5);
  out.writeln("births =", age::births(n, beta, grid).item<double>(), " exact", 0.5 * std::exp(-2.0));
}
