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
  const pluss::Series f = x.sin().mul(y.cos());  // f = sin x cos y on a 2-D grid

  const pluss::Series grad = spatial::gradient(f, grid);   // [2, 32, 32]: component axis first, then the grid
  out.writeln("gradient shape: ", grad.size(0), " x ", grad.size(1), " x ", grad.size(2));
  out.writeln("df/dx error ", grad.select(0, 0).sub(x.cos().mul(y.cos())).abs().max().item<double>(), ", df/dy error ", grad.select(0, 1).sub(x.sin().mul(y.sin()).neg()).abs().max().item<double>());
  out.writeln("compact laplacian error against -2 f: ", spatial::laplacian(f, grid).add(f.mul(2.0)).abs().max().item<double>());
  out.writeln("wide laplacian error against -2 f:    ", spatial::wide_laplacian(f, grid).add(f.mul(2.0)).abs().max().item<double>());
  out.writeln("divergence of the gradient, error against -2 f: ", spatial::divergence(grad, grid).add(f.mul(2.0)).abs().max().item<double>());
  out.writeln("curl of the gradient (should be zero): ", spatial::curl(grad, grid).abs().max().item<double>());
  const pluss::Series rotation = y.sin().unsqueeze(0).unite(std::vector<pluss::Series>{x.cos().neg().unsqueeze(0)}, 0);  // (sin y, -cos x) has no divergence
  out.writeln("divergence of (sin y, -cos x): ", spatial::divergence(rotation, grid).abs().max().item<double>());
  out.writeln("curl of (sin y, -cos x), error against sin x - cos y: ", spatial::curl(rotation, grid).sub(x.sin().sub(y.cos())).abs().max().item<double>());
}
