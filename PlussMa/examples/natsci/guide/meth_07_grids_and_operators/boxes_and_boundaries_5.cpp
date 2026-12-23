#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace common = pluss::ma::natsci::common;
namespace spatial = common::spatial;

using Field = common::Dimensionless;
using Flux = common::DimensionQuotient<Field, common::Length>;
using Value = common::ScalarQuantity<Field>;
using Slope = common::ScalarQuantity<Flux>;
using Len = common::ScalarQuantity<common::Length>;

// cell-centred coordinates of a box grid along one axis
static pluss::Series centres(const spatial::BoxGrid &grid, std::int64_t axis) {
  const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
  std::vector<std::int64_t> view(grid.shape().size(), 1);
  view[static_cast<std::size_t>(axis)] = n;
  return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
}
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(3).with_sep(""));
  // the line u = 2 x has du/dx = +2 at BOTH walls, but flux rules are given along the OUTWARD normal, which points the other way at the low wall
  const auto grid = spatial::make_box_grid({5}, {Len::from_si(0.25)});
  const auto u = common::SeriesQuantity<Field>::from_si(centres(grid, 0).mul(2.0));
  const auto wrong = spatial::make_bounds<Field>(grid, {spatial::flux_bc(spatial::Face{0, spatial::Side::Low}, Slope::from_si(2.0)), spatial::flux_bc(spatial::Face{0, spatial::Side::High}, Slope::from_si(2.0))});
  const auto right = spatial::make_bounds<Field>(grid, {spatial::flux_bc(spatial::Face{0, spatial::Side::Low}, Slope::from_si(-2.0)), spatial::flux_bc(spatial::Face{0, spatial::Side::High}, Slope::from_si(2.0))});
  out.writeln("low-wall flux +2: second derivative at the first cell ", spatial::second_partial(u, grid, wrong, 0).si_value().select(0, 0).item<double>(), "  (a straight line should give 0)");
  out.writeln("low-wall flux -2: second derivative at the first cell ", spatial::second_partial(u, grid, right, 0).si_value().select(0, 0).item<double>());
}
