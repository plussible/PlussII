#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 1.0, .nodes = 5};
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.1); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  auto n = pluss::make_series({0.0, 0.0, 0.0, 0.0, 1.0});
  for (int i = 0; i < 3; ++i) {
    n = age::step(n, model, grid);
    out.writeln("step", i + 1, " last node =", n.select(0, 4).item<double>(), " exact", std::exp(-0.1 * (i + 1)));
  }
}
