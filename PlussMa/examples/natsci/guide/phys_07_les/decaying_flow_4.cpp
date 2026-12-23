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
  const auto density = common::ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = common::ScalarQuantity<fluids::KinematicViscosity>::from_si(1e-3);
  const auto zero = common::ScalarQuantity<common::Time>::from_si(0.0), width = common::ScalarQuantity<common::Time>::from_si(0.01);

  // the implicit-explicit rule treats the viscosity as a single number, which a closure that varies in space cannot be
  les::Closure closure;
  fluids::StepOptions options;
  options.rule = fluids::StepRule::Imex1;
  try {
    (void)les::advance(state, grid, density, viscosity, closure, zero, width, options);
  } catch (const pluss::Error &e) {
    out.writeln("Imex1 with a closure: ", e.message());
  }
  // a constant below -1 is not the 'use the default' sentinel: it is refused
  closure.constant = -2.0;
  try {
    (void)les::eddy_viscosity(state, grid, closure);
  } catch (const pluss::Error &e) {
    out.writeln("a negative constant: ", e.message());
  }
  // a zero constant is allowed and switches the model off: the eddy viscosity is exactly zero
  closure.constant = 0.0;
  out.writeln("a zero constant gives a largest eddy viscosity of ", les::eddy_viscosity(state, grid, closure).si_value().max().item<double>());
}
