#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(0));
  const auto times = pluss::make_series({1990.0, 1992.0, 1994.0, 1998.0, 2002.0});
  const auto grid = pva::to_grid(times, pluss::make_series({50.0, 55.0, 61.0, 70.0, 88.0}), 2.0);
  out.writeln("times  =", grid.times.items<double>());
  out.writeln("counts =", grid.counts.items<double>());
  out.print_defaults(PrintOptions{}.fixed(3));
  out.writeln("observed fraction =", grid.counts.isnan().logical_not().to(pluss::ScalarType::Float64).mean().item<double>());
}
