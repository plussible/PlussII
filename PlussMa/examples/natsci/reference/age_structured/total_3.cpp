#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace age = pluss::subsp::natsci::biology::population::age_structured;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3));
  for (double h : {0.2, 0.1, 0.05}) {
    const age::Grid grid{.step = h, .nodes = static_cast<std::int64_t>(std::round(3.0 / h)) + 1};
    out.writeln("step =", h, " error =", age::total(grid.ages().neg().exp(), grid).item<double>() - (1.0 - std::exp(-3.0)));
  }
}
