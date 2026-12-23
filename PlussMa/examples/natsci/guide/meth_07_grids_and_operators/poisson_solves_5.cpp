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
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  const double two_pi = 2.0 * std::numbers::pi;
  const std::int64_t n = 32;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const pluss::Series x = coordinate(grid, 0), y = coordinate(grid, 1);
  // two potentials that differ by the constant 5 have the same laplacian, so the equation cannot tell them apart
  const pluss::Series u = x.sin().mul(y.sin());
  const auto result = spatial::solve_poisson(spatial::laplacian(u.add(5.0), grid), grid);
  out.writeln("mean of the potential that was solved for: ", u.add(5.0).mean().item<double>());
  out.writeln("mean of the returned solution:             ", std::abs(result.solution.mean().item<double>()));
  out.writeln("returned solution + 5 against the original, largest difference: ", result.solution.add(5.0).sub(u.add(5.0)).abs().max().item<double>());
}
