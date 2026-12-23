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
  const std::int64_t n = 16;
  const auto grid = spatial::make_box_grid({n}, {Len::from_si(1.0 / static_cast<double>(n))});
  const pluss::Series x = centres(grid, 0);
  const auto closed = spatial::make_bounds<Field>(grid, {spatial::flux_bc(spatial::Face{0, spatial::Side::Low}, Slope::from_si(0.0)), spatial::flux_bc(spatial::Face{0, spatial::Side::High}, Slope::from_si(0.0))});
  try {  // with no flow through either wall the source must add up to zero; this one adds up to 1
    spatial::solve_poisson(x.mul(0.0).add(1.0), grid, closed);
  } catch (const pluss::Error &e) { out.writeln("sealed box, source with a net total: ", e.message()); }
  try {  // only one of the two walls given
    spatial::make_bounds<Field>(grid, {spatial::value_bc(spatial::Face{0, spatial::Side::Low}, Value::from_si(0.0))});
  } catch (const pluss::Error &e) { out.writeln("one wall of two: ", e.message()); }
  try {  // a wall on an axis the grid does not have
    spatial::make_bounds<Field>(grid, {spatial::value_bc(spatial::Face{1, spatial::Side::Low}, Value::from_si(0.0)), spatial::value_bc(spatial::Face{0, spatial::Side::High}, Value::from_si(0.0))});
  } catch (const pluss::Error &e) { out.writeln("a wall on axis 1 of a 1-D grid: ", e.message()); }
  try {  // the Fourier method needs a periodic grid
    spatial::PoissonOptions options;
    options.method = spatial::PoissonMethod::Fft;
    spatial::solve_poisson(x.sin(), grid, spatial::make_bounds<Field>(grid, {spatial::value_bc(spatial::Face{0, spatial::Side::Low}, Value::from_si(0.0)), spatial::value_bc(spatial::Face{0, spatial::Side::High}, Value::from_si(0.0))}), options);
  } catch (const pluss::Error &e) { out.writeln("Fft on a box: ", e.message()); }
  try {  // the wide stencil is a periodic-grid operator
    spatial::PoissonOptions options;
    options.stencil = spatial::PoissonStencil::Wide;
    spatial::solve_poisson(x.sin(), grid, spatial::make_bounds<Field>(grid, {spatial::value_bc(spatial::Face{0, spatial::Side::Low}, Value::from_si(0.0)), spatial::value_bc(spatial::Face{0, spatial::Side::High}, Value::from_si(0.0))}), options);
  } catch (const pluss::Error &e) { out.writeln("wide stencil on a box: ", e.message()); }
}
