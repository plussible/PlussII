#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mu = pluss::make_series({0.1, 0.2, 0.4});
  const auto l = age::survivorship(ages.mul(0.0).add(1.0).mul(mu.reshape({3, 1})), grid);
  const auto below = l.lt(0.5).to(pluss::ScalarType::Float64).sum(-1, false);
  out.writeln("mu            =", mu.items<double>());
  out.writeln("median age    =", l.ge(0.5).to(pluss::ScalarType::Float64).sum(-1, false).mul(grid.step).items<double>());
  out.writeln("ln 2 / mu     =", mu.reciprocal().mul(std::log(2.0)).items<double>());
}
