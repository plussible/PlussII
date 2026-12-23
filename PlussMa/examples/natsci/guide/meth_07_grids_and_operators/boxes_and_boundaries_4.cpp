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

static pluss::Series noise(std::int64_t n) {
  std::vector<double> v(static_cast<std::size_t>(n * n));
  std::uint64_t state = 12345;
  for (double &e : v) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    e = static_cast<double>(state >> 11) / 9007199254740992.0 - 0.5;
  }
  return pluss::make_series(v, {n, n}).to(pluss::ScalarType::Float64);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2).with_sep(""));
  // 2-D: u = sin(pi x) cos(pi y) on the unit square, u = 0 on the two x walls, du/dy = 0 on the two y walls; laplacian u = -2 pi^2 u
  const double pi = std::numbers::pi;
  for (std::int64_t n : {16, 24, 32, 64, 128}) {
    const Len h = Len::from_si(1.0 / static_cast<double>(n));
    const auto grid = spatial::make_box_grid({n, n}, {h, h});
    const auto rules = spatial::make_bounds<Field>(grid, {spatial::value_bc(spatial::Face{0, spatial::Side::Low}, Value::from_si(0.0)), spatial::value_bc(spatial::Face{0, spatial::Side::High}, Value::from_si(0.0)),
                                                          spatial::flux_bc(spatial::Face{1, spatial::Side::Low}, Slope::from_si(0.0)), spatial::flux_bc(spatial::Face{1, spatial::Side::High}, Slope::from_si(0.0))});
    const pluss::Series x = centres(grid, 0), y = centres(grid, 1);
    const pluss::Series exact = x.mul(pi).sin().mul(y.mul(pi).cos());
    const pluss::Series rhs = exact.mul(-2.0 * pi * pi);
    spatial::PoissonOptions cg;
    cg.method = spatial::PoissonMethod::ConjugateGradient;
    cg.solve.max_iterations = 5000;
    const auto smooth = spatial::solve_poisson(rhs, grid, rules);                 // Auto
    const auto a = spatial::solve_poisson(noise(n), grid, rules);                 // an irregular source needs many modes
    const auto b = spatial::solve_poisson(noise(n), grid, rules, cg);
    out.writeln(n, " x ", n, ": error ", smooth.solution.sub(exact).abs().max().item<double>(), " | irregular source: Auto ", a.iterations, " iterations, plain conjugate gradient ", b.iterations);
  }
}
