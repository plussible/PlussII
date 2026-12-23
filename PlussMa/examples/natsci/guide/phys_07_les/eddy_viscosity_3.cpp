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
  const auto velocity = x.cos().neg().mul(y.sin()).unsqueeze(0).unite(std::vector<pluss::Series>{x.sin().mul(y.cos()).unsqueeze(0)}, 0);
  const auto state = fluids::make_state(common::SeriesQuantity<common::Speed>::from_si(velocity), common::SeriesQuantity<common::Pressure>::from_si(velocity.select(0, 0).mul(0.0)), grid);

  // the eddy viscosity is (C Delta)^2 times a property of the flow, so it scales with the square of the constant and of the filter width
  les::Closure closure;
  closure.model = les::Model::Smagorinsky;
  const double base = les::eddy_viscosity(state, grid, closure).si_value().max().item<double>();
  out.writeln("default constant 0.17 and width = cell size: ", base);
  closure.constant = 0.34;
  out.writeln("constant doubled:                            ", les::eddy_viscosity(state, grid, closure).si_value().max().item<double>(), "  (ratio ", les::eddy_viscosity(state, grid, closure).si_value().max().item<double>() / base, ")");
  closure.constant = -1.0;
  closure.width = 2.0 * two_pi / n;
  out.writeln("filter width doubled:                        ", les::eddy_viscosity(state, grid, closure).si_value().max().item<double>(), "  (ratio ", les::eddy_viscosity(state, grid, closure).si_value().max().item<double>() / base, ")");
  // the other two models have their own default constants
  closure.width = 0.0;
  closure.model = les::Model::Wale;
  out.writeln("WALE with its default constant 0.325:        ", les::eddy_viscosity(state, grid, closure).si_value().max().item<double>());
}
