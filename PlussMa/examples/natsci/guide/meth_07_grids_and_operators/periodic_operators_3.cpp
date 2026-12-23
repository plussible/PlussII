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
  const std::int64_t n = 64;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const pluss::Series x = coordinate(grid, 0), y = coordinate(grid, 1);

  // transport of a temperature-like field by a uniform wind u = (2, 1) m/s: u . grad f for f = sin x sin y
  const pluss::Series wind = x.mul(0.0).add(2.0).unsqueeze(0).unite(std::vector<pluss::Series>{x.mul(0.0).add(1.0).unsqueeze(0)}, 0);
  const pluss::Series f = x.sin().mul(y.sin());
  const pluss::Series exact = x.cos().mul(y.sin()).mul(2.0).add(x.sin().mul(y.cos()));
  out.writeln("advect(u, f) against 2 cos x sin y + sin x cos y: ", spatial::advect(wind, f, grid).sub(exact).abs().max().item<double>());

  // quantities carry their dimension through the operators: a pressure field gives a pressure per length
  const auto pressure = common::SeriesQuantity<common::Pressure>::from_si(f.mul(100.0));
  const auto gradient = spatial::partial(pressure, grid, 0);
  static_assert(std::same_as<decltype(gradient)::dimension, common::DimensionQuotient<common::Pressure, common::Length>>);
  out.writeln("d p / d x (a pressure per length), largest value: ", gradient.si_value().abs().max().item<double>(), "   (exact 100)");

  // the forward and backward differences compose into the compact Laplacian
  const pluss::Series composed = spatial::back_diff(spatial::fwd_diff(f, grid, 0), grid, 0);
  out.writeln("back_diff(fwd_diff(f)) against second_partial(f): ", composed.sub(spatial::second_partial(f, grid, 0)).abs().max().item<double>());
  // a batch of two fields in one call: leading axes are left alone
  const pluss::Series batch = f.unsqueeze(0).unite(std::vector<pluss::Series>{f.mul(3.0).unsqueeze(0)}, 0);
  const pluss::Series db = spatial::partial(batch, grid, 0);
  out.writeln("batch of two fields: derivative shape ", db.size(0), " x ", db.size(1), " x ", db.size(2), ", largest value of the tripled field / largest of the first = ", db.select(0, 1).abs().max().item<double>() / db.select(0, 0).abs().max().item<double>());
}
