#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  const auto n0 = ages.lt(1.0).to(pluss::ScalarType::Float64);
  const auto path = age::trajectory(n0, model, grid, 200);
  const auto young = age::total(path.slice(1, 0, 11, 1), age::Grid{.step = 0.1, .nodes = 11});
  out.writeln("share below age 1 at t = 0, 5, 10, 15, 20 =", young.div(age::total(path, grid)).slice(0, 0, 201, 50).items<double>());
  out.writeln("stable share =", 1.0 - std::exp(-0.5));
}
