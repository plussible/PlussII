#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace spatial = common::spatial;
namespace fluids = natsci::physics::fluids;

static constexpr double two_pi = 2.0 * std::numbers::pi;

// cell-centred coordinate of every cell along one axis of a periodic 2-D grid
static pluss::Series coordinate(const spatial::PeriodicGrid &grid, std::int64_t axis) {
  const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
  std::vector<std::int64_t> view(2, 1);
  view[static_cast<std::size_t>(axis)] = n;
  return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
}

// the Taylor-Green vortex, an exact solution of the 2-D equations for a fluid of viscosity nu
static pluss::Series velocity_at(const spatial::PeriodicGrid &grid, double nu, double t) {
  const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
  const double decay = std::exp(-2.0 * nu * t);
  const auto u = x.cos().neg().mul(y.sin()).mul(decay);
  const auto v = x.sin().mul(y.cos()).mul(decay);
  return u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
}


// advance a Taylor-Green vortex of viscosity nu on an n x n grid with the given rule and number of steps; returns (largest velocity error, kinetic energy ratio)
static pluss::Series run_velocity(std::int64_t n, double nu, double end_time, fluids::StepRule rule, int steps) {
  const auto density = common::ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = common::ScalarQuantity<fluids::KinematicViscosity>::from_si(nu);
  fluids::StepOptions options;
  options.rule = rule;
  options.guard.enforce = false;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const auto start = velocity_at(grid, nu, 0.0);
  auto state = fluids::make_state(common::SeriesQuantity<common::Speed>::from_si(start), common::SeriesQuantity<common::Pressure>::from_si(start.select(0, 0).mul(0.0)), grid);
  state = fluids::project(state, grid, density, common::ScalarQuantity<common::Time>::from_si(1.0), options.projection).state;
  const double dt = end_time / steps;
  for (int k = 0; k < steps; ++k)
    state = fluids::advance(state, grid, density, viscosity, common::ScalarQuantity<common::Time>::from_si(k * dt), common::ScalarQuantity<common::Time>::from_si(dt), options).state;
  return state.velocity().si_value();
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(10).with_sep(""));
  // time stepping on its own: compare each rule with a very accurate run on the same 32 x 32 grid (third-order rule, 320 steps),
  // so that only the error of the time stepping is measured
  const auto reference = run_velocity(32, 0.1, 0.4, fluids::StepRule::Rk3, 320);
  const std::vector<std::pair<const char *, fluids::StepRule>> rules = {{"Euler", fluids::StepRule::Euler}, {"Rk2  ", fluids::StepRule::Rk2}, {"Rk3  ", fluids::StepRule::Rk3}};
  for (const auto &rule : rules) {
    std::vector<double> errors;
    for (int steps : {10, 20, 40}) errors.push_back(run_velocity(32, 0.1, 0.4, rule.second, steps).sub(reference).abs().amax().item<double>());
    out.writeln(rule.first, ": error with 10, 20, 40 steps = ", errors, ", ratios ", errors[0] / errors[1], ", ", errors[1] / errors[2]);
  }
}
