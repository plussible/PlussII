#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace spatial = common::spatial;

static pluss::Series coordinate(const spatial::PeriodicGrid &grid, std::int64_t axis) {
  const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
  std::vector<std::int64_t> view(grid.shape().size(), 1);
  view[static_cast<std::size_t>(axis)] = n;
  return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
}
int main() {
  OutputEngine out;
  const double two_pi = 2.0 * std::numbers::pi;
  const std::int64_t n = 16;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const pluss::Series x = coordinate(grid, 0), y = coordinate(grid, 1);
  try {  // a source whose total is not zero: on a periodic domain nothing can balance it
    spatial::solve_poisson(x.sin().mul(y.sin()).add(1.0), grid);
  } catch (const pluss::Error &e) { out.writeln("non-zero mean: ", e.message()); }
  try {  // the wide stencil with multigrid
    spatial::PoissonOptions options;
    options.stencil = spatial::PoissonStencil::Wide;
    options.method = spatial::PoissonMethod::Multigrid;
    spatial::solve_poisson(x.sin().mul(y.sin()), grid, options);
  } catch (const pluss::Error &e) { out.writeln("wide + multigrid: ", e.message()); }
  try {  // an integer right-hand side
    spatial::solve_poisson(pluss::series::zeros({n, n}, pluss::Config{}.with_dtype(pluss::ScalarType::Int64)), grid);
  } catch (const pluss::Error &e) { out.writeln("integer source: ", e.message()); }
}
