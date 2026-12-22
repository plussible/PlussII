#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  const age::Grid grid{.step = 0.1, .nodes = 200};
  const auto ages = grid.ages();
  const auto t = age::euler_lotka(ages.mul(0.0).add(0.2), ages.mul(0.0).add(0.5), grid);
  out.writeln("r  =", t.r.item<double>(), " exact 0.3");
  out.writeln("R0 =", t.r0.item<double>(), " exact 2.5");
}
