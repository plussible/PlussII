#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace spatial = common::spatial;
namespace fluids = natsci::physics::fluids;
namespace les = fluids::les;

static constexpr double two_pi = 2.0 * std::numbers::pi;

static pluss::Series coordinate(const spatial::PeriodicGrid &grid, std::int64_t axis) {
  const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
  std::vector<std::int64_t> view(2, 1);
  view[static_cast<std::size_t>(axis)] = n;
  return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  const std::int64_t n = 16;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
  // the Taylor-Green vortex u = (-cos x sin y, sin x cos y): its strain is S11 = -S22 = sin x sin y and S12 = 0, so |S| = 2 |sin x sin y|
  const auto velocity = x.cos().neg().mul(y.sin()).unsqueeze(0).unite(std::vector<pluss::Series>{x.sin().mul(y.cos()).unsqueeze(0)}, 0);
  const auto state = fluids::make_state(common::SeriesQuantity<common::Speed>::from_si(velocity),
                                        common::SeriesQuantity<common::Pressure>::from_si(velocity.select(0, 0).mul(0.0)), grid);

  les::Closure smagorinsky;
  smagorinsky.model = les::Model::Smagorinsky;  // the constant defaults to 0.17
  const auto nut = les::eddy_viscosity(state, grid, smagorinsky).si_value();
  const double delta = two_pi / n;  // the filter width defaults to the cell size
  const auto exact = x.sin().mul(y.sin()).abs().mul(2.0 * std::pow(0.17 * delta, 2));
  out.writeln("filter width ", delta, ", Smagorinsky constant 0.17");
  out.writeln("largest eddy viscosity ", nut.max().item<double>(), " m^2/s; from the formula (Cs Delta)^2 |S| = ", exact.max().item<double>());
  out.writeln("largest difference between the two fields ", nut.sub(exact).abs().max().item<double>());
  out.writeln("eddy viscosity where the strain is largest (cell 4, 4): ", nut.select(0, 4).select(0, 4).item<double>(), "; next to the point where it vanishes (cell 0, 0): ", nut.select(0, 0).select(0, 0).item<double>());
}
