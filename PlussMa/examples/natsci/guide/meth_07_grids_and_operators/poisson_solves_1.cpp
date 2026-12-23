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
  out.print_defaults(PrintOptions{}.sci(2).with_sep(""));
  const double two_pi = 2.0 * std::numbers::pi;
  for (std::int64_t n : {16, 32, 64}) {
    const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
    const pluss::Series x = coordinate(grid, 0), y = coordinate(grid, 1);
    const pluss::Series exact = x.sin().mul(y.sin());           // we want u with laplacian(u) = rhs ...
    const pluss::Series rhs = exact.mul(-2.0);                   // ... and rhs = -2 sin x sin y, so u = sin x sin y
    const auto result = spatial::solve_poisson(rhs, grid);
    out.writeln(n, " x ", n, ": error ", result.solution.sub(exact).abs().max().item<double>(), ", relative residual ", result.relative_residual.max().item<double>(),
                ", iterations ", result.iterations);
  }
}
