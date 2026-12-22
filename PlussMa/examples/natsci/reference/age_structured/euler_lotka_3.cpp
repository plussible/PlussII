#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  const auto t = age::euler_lotka(ages.mul(0.0).add(0.2), ages.mul(0.0).add(0.5), grid);
  const auto n0 = ages.lt(1.0).to(pluss::ScalarType::Float64);
  const auto n = age::simulate(n0, model, grid, 200);
  const auto next = age::simulate(n, model, grid, 100);
  out.writeln("simulated r =", age::total(next, grid).div(age::total(n, grid)).log().div(10.0).item<double>());
  out.writeln("Euler-Lotka =", t.r.item<double>());
}
