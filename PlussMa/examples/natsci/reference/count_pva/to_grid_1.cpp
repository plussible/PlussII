#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto grid = pva::to_grid(pluss::make_series({0.0, 1.0, 2.0, 4.0, 5.0, 8.0}), pluss::make_series({120.0, 130.0, 125.0, 150.0, 160.0, 170.0}), 1.0);
  out.writeln("times  =", grid.times.items<double>());
  out.writeln("counts =", grid.counts.items<double>());
}
