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
  // five cells of width 0.25 (a box of length 1.25); the field is the straight line u = 2 x measured at the cell centres
  const auto grid = spatial::make_box_grid({5}, {Len::from_si(0.25)});
  const pluss::Series x = centres(grid, 0);
  const auto u = common::SeriesQuantity<Field>::from_si(x.mul(2.0));
  out.writeln("cell values: ", u.si_value().host<double>()[0], " ", u.si_value().host<double>()[1], " ", u.si_value().host<double>()[2], " ", u.si_value().host<double>()[3], " ", u.si_value().host<double>()[4]);

  // value rules (u fixed on the wall) and flux rules (du/dx fixed on the wall)
  const auto walls = spatial::make_bounds<Field>(grid, {spatial::value_bc(spatial::Face{0, spatial::Side::Low}, Value::from_si(0.0)),
                                                        spatial::value_bc(spatial::Face{0, spatial::Side::High}, Value::from_si(2.5))});
  const auto g1 = spatial::ghosts(u, grid, walls, 0);
  out.writeln("value rules u = 0 and u = 2.5: ghost cells ", g1.low.si_value().item<double>(), " and ", g1.high.si_value().item<double>(), "  (2 * wall value - nearest cell)");
  out.writeln("   derivative at every cell: ", spatial::partial(u, grid, walls, 0).si_value().host<double>()[0], " ... ", spatial::partial(u, grid, walls, 0).si_value().host<double>()[4], "   (exact 2)");

  const auto slopes = spatial::make_bounds<Field>(grid, {spatial::flux_bc(spatial::Face{0, spatial::Side::Low}, Slope::from_si(-2.0)),
                                                         spatial::flux_bc(spatial::Face{0, spatial::Side::High}, Slope::from_si(2.0))});
  const auto g2 = spatial::ghosts(u, grid, slopes, 0);
  out.writeln("flux rules -2 (low wall) and +2 (high wall), the derivative along the outward normal: ghost cells ", g2.low.si_value().item<double>(), " and ", g2.high.si_value().item<double>(), "  (nearest cell + flux * cell width)");
  out.writeln("   second derivative with these rules, largest value: ", spatial::second_partial(u, grid, slopes, 0).si_value().abs().max().item<double>());
}
