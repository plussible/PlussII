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
  const auto stable = ages.mul(-0.5).exp();
  const auto newborns = ages.lt(1.0).to(pluss::ScalarType::Float64);
  const auto n0 = pluss::series::pile({stable, newborns.mul(age::total(stable, grid).item<double>() / age::total(newborns, grid).item<double>())}, 0);
  const auto n = age::simulate(n0, model, grid, 200);
  out.writeln("totals at t = 20 =", age::total(n, grid).items<double>());
  out.writeln("growth rates r over the last unit =", age::total(age::simulate(n, model, grid, 10), grid).div(age::total(n, grid)).log().items<double>());
}
