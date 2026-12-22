#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  const auto n0 = ages.mul(-0.5).exp();  // the stable age density for r = 0.3, mu = 0.2
  const auto n1 = age::step(n0, model, grid);
  out.writeln("total ratio =", age::total(n1, grid).div(age::total(n0, grid)).item<double>(), " exp(r h) =", std::exp(0.3 * grid.step));
  out.writeln("newborn node =", n1.select(0, 0).item<double>(), " previous =", n0.select(0, 0).item<double>());
}
