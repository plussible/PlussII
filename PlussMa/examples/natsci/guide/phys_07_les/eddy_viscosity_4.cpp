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

static double kinetic_energy(const fluids::IncompressibleState &state) { return 0.5 * state.velocity().si_value().square().sum(0, false).mean().item<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6).with_sep(""));
  const std::int64_t n = 32;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const auto y = coordinate(grid, 1);
  // a laminar shear flow u = sin y has nothing to model: any viscosity the closure adds is an error of the model, not physics
  const auto u = y.sin();
  const auto velocity = u.unsqueeze(0).unite(std::vector<pluss::Series>{u.mul(0.0).unsqueeze(0)}, 0);
  const auto start = fluids::make_state(common::SeriesQuantity<common::Speed>::from_si(velocity), common::SeriesQuantity<common::Pressure>::from_si(u.mul(0.0)), grid);
  const auto density = common::ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = common::ScalarQuantity<fluids::KinematicViscosity>::from_si(1e-3);
  fluids::StepOptions options;
  options.rule = fluids::StepRule::Rk3;
  options.guard.enforce = false;
  const double e0 = kinetic_energy(start);
  out.writeln("exact decay of the laminar flow: ", e0 * std::exp(-2.0 * 1e-3 * 0.5), " after t = 0.5, from ", e0);
  for (auto model : {les::Model::Smagorinsky, les::Model::Wale}) {
    les::Closure closure;
    closure.model = model;
    auto state = start;
    for (int k = 0; k < 50; ++k)
      state = les::advance(state, grid, density, viscosity, closure, common::ScalarQuantity<common::Time>::from_si(k * 0.01), common::ScalarQuantity<common::Time>::from_si(0.01), options).state;
    out.writeln(model == les::Model::Smagorinsky ? "Smagorinsky" : "WALE       ", ": kinetic energy after t = 0.5 is ", kinetic_energy(state));
  }
}
