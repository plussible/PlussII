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
  out.print_defaults(PrintOptions{}.sci(2).with_sep(""));
  // u'' = -pi^2 cos(pi x) on (0, 1) with u'(0) = u'(1) = 0: the solution cos(pi x) + C is known only up to the constant C
  const double pi = std::numbers::pi;
  const std::int64_t n = 64;
  const auto grid = spatial::make_box_grid({n}, {Len::from_si(1.0 / static_cast<double>(n))});
  const pluss::Series x = centres(grid, 0);
  const auto walls = spatial::make_bounds<Field>(grid, {spatial::flux_bc(spatial::Face{0, spatial::Side::Low}, Slope::from_si(0.0)),
                                                        spatial::flux_bc(spatial::Face{0, spatial::Side::High}, Slope::from_si(0.0))});
  out.writeln("every wall is a flux rule: all_flux() = ", walls.all_flux() ? "yes" : "no");
  const pluss::Series exact = x.mul(pi).cos();
  const pluss::Series rhs = exact.mul(-pi * pi);
  const auto result = spatial::solve_poisson(rhs, grid, walls);
  out.writeln("mean of the returned solution: ", std::abs(result.solution.mean().item<double>()), " (the constant is fixed to zero mean)");
  out.writeln("error against cos(pi x) - mean(cos(pi x)): ", result.solution.sub(exact.sub(exact.mean())).abs().max().item<double>());
  out.writeln("relative residual ", result.relative_residual.max().item<double>(), " after ", result.iterations, " iterations");
}
