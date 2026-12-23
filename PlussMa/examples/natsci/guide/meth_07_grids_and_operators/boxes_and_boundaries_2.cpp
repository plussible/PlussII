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
  // u'' = -pi^2 sin(pi x) on (0, 1) with u(0) = u(1) = 0 has the solution u = sin(pi x)
  const double pi = std::numbers::pi;
  double previous = 0.0;
  for (std::int64_t n : {16, 32, 64}) {
    const auto grid = spatial::make_box_grid({n}, {Len::from_si(1.0 / static_cast<double>(n))});
    const pluss::Series x = centres(grid, 0);
    const auto walls = spatial::make_bounds<Field>(grid, {spatial::value_bc(spatial::Face{0, spatial::Side::Low}, Value::from_si(0.0)),
                                                          spatial::value_bc(spatial::Face{0, spatial::Side::High}, Value::from_si(0.0))});
    const pluss::Series rhs = x.mul(pi).sin().mul(-pi * pi);
    const auto result = spatial::solve_poisson(rhs, grid, walls);
    const double error = result.solution.sub(x.mul(pi).sin()).abs().max().item<double>();
    out.writeln(n, " cells: error ", error, ", iterations ", result.iterations, previous > 0.0 ? "   error ratio " : "", previous > 0.0 ? std::to_string(previous / error) : "");
    previous = error;
  }
}
