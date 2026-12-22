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
  const auto n0 = ages.mul(-0.5).exp();  // the stable age density for r = 0.3, mu = 0.2
  const auto path = age::trajectory(n0, model, grid, 50);
  const auto totals = age::total(path, grid);
  out.writeln("shape =", path.sizes());
  out.writeln("total / total(0) =", totals.slice(0, 0, 51, 10).div(totals.select(0, 0)).items<double>());
  out.writeln("exp(0.3 t)       =", pluss::series::arange(0.0, 51.0, 10.0, pluss::ScalarType::Float64).mul(0.1 * 0.3).exp().items<double>());
}
