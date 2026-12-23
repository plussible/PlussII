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
  const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
  const auto velocity = x.cos().neg().mul(y.sin()).unsqueeze(0).unite(std::vector<pluss::Series>{x.sin().mul(y.cos()).unsqueeze(0)}, 0);
  auto start = fluids::make_state(common::SeriesQuantity<common::Speed>::from_si(velocity), common::SeriesQuantity<common::Pressure>::from_si(velocity.select(0, 0).mul(0.0)), grid);
  start = fluids::project(start, grid, common::ScalarQuantity<fluids::Density>::from_si(1.0), common::ScalarQuantity<common::Time>::from_si(1.0)).state;

  const auto density = common::ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = common::ScalarQuantity<fluids::KinematicViscosity>::from_si(1e-3);  // a thin fluid: the resolved flow loses almost nothing to viscosity
  fluids::StepOptions options;
  options.rule = fluids::StepRule::Rk3;
  options.guard.enforce = false;
  les::Closure closure;
  closure.model = les::Model::Smagorinsky;

  const int steps = 50;
  const double dt = 0.01;
  auto plain = start, modelled = start;
  double integrated = 0.0;  // the energy the closure takes out, added up step by step from the subgrid dissipation
  for (int k = 0; k < steps; ++k) {
    const auto when = common::ScalarQuantity<common::Time>::from_si(k * dt), width = common::ScalarQuantity<common::Time>::from_si(dt);
    integrated += les::sgs_dissipation(modelled, grid, closure).reshape({}).item<double>() * dt;
    plain = fluids::advance(plain, grid, density, viscosity, when, width, options).state;
    modelled = les::advance(modelled, grid, density, viscosity, closure, when, width, options).state;
  }
  const double e0 = kinetic_energy(start), plain_loss = e0 - kinetic_energy(plain), model_loss = e0 - kinetic_energy(modelled);
  out.writeln("kinetic energy at the start ", e0);
  out.writeln("energy lost with molecular viscosity alone (exact ", e0 * (1.0 - std::exp(-4.0 * 1e-3 * steps * dt)), "): ", plain_loss);
  out.writeln("energy lost with the closure added:                          ", model_loss);
  out.writeln("the subgrid dissipation summed over the run:                  ", integrated);
  out.writeln("loss beyond the molecular part, and the subgrid dissipation:   ", model_loss - plain_loss, " vs ", integrated);
  out.writeln("mean eddy viscosity at the end ", les::eddy_viscosity(modelled, grid, closure).si_value().mean().item<double>(), " against a molecular viscosity of 0.001");
}
