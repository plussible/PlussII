#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(8));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  out.writeln("total =", age::total(ages.neg().exp(), grid).item<double>());
}
