#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &total) { return a.mul(0.0).add(total.unsqueeze(-1).mul(0.1).add(0.2)); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity, .density_dependent = true};
  const auto n0 = ages.neg().exp();
  for (int steps : {0, 50, 150, 400, 1000})
    out.writeln("t =", steps * grid.step, " total =", age::total(age::simulate(n0, model, grid, steps), grid).item<double>());
}
