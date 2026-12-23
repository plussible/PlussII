#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace spatial = common::spatial;

// cell-centred coordinates of a periodic grid along one axis, broadcast over the whole grid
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
  double previous_d1 = 0.0, previous_d2 = 0.0;
  for (std::int64_t n : {16, 32, 64}) {
    const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    const auto grid = spatial::make_periodic_grid({n}, {h});
    const pluss::Series x = coordinate(grid, 0);
    const pluss::Series f = x.sin();
    const double e1 = spatial::partial(f, grid, 0).sub(x.cos()).abs().max().item<double>();              // d/dx sin x = cos x
    const double e2 = spatial::second_partial(f, grid, 0).add(f).abs().max().item<double>();             // d2/dx2 sin x = -sin x
    out.writeln(n, " cells: first-derivative error ", e1, ", second-derivative error ", e2);
    if (previous_d1 > 0.0) out.writeln("          error ratios against the coarser grid: ", previous_d1 / e1, " and ", previous_d2 / e2);
    previous_d1 = e1;
    previous_d2 = e2;
  }
}
