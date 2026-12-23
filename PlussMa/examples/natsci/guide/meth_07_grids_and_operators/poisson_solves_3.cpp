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
  const std::int64_t n = 32;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const pluss::Series x = coordinate(grid, 0), y = coordinate(grid, 1);
  const pluss::Series exact = x.sin().mul(y.sin());
  // three sources in ONE call: the same pattern scaled by 1, 2 and 3 in a leading batch axis
  const pluss::Series scale = pluss::make_series(std::vector<double>{1.0, 2.0, 3.0}, {3, 1, 1}).to(pluss::ScalarType::Float64);
  const pluss::Series rhs = exact.mul(-2.0).unsqueeze(0).mul(scale);
  spatial::PoissonOptions compact, wide;
  wide.stencil = spatial::PoissonStencil::Wide;
  const auto a = spatial::solve_poisson(rhs, grid, compact);
  const auto b = spatial::solve_poisson(rhs, grid, wide);
  out.writeln("batched solution shape: ", a.solution.size(0), " x ", a.solution.size(1), " x ", a.solution.size(2));
  for (std::int64_t k = 0; k < 3; ++k)
    out.writeln("lane ", k, ": compact error ", a.solution.select(0, k).sub(exact.mul(static_cast<double>(k + 1))).abs().max().item<double>(), ", wide error ",
                b.solution.select(0, k).sub(exact.mul(static_cast<double>(k + 1))).abs().max().item<double>());
  out.writeln("wide solution satisfies the wide equation: residual ", spatial::wide_laplacian(b.solution, grid).sub(rhs).abs().max().item<double>());
  out.writeln("compact solution satisfies the compact equation: residual ", spatial::laplacian(a.solution, grid).sub(rhs).abs().max().item<double>());
}
