#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto mortality = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.2); };
  const auto fecundity = [](const pluss::Series &a, const pluss::Series &) { return a.mul(0.0).add(0.5); };
  const age::Model model{.mortality = mortality, .fecundity = fecundity};
  try {
    age::simulate(pluss::make_series({1.0, 0.5, 0.25}), model, grid, 1);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
