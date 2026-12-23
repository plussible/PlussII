#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace spatial = common::spatial;
namespace fluids = natsci::physics::fluids;
namespace rans = fluids::rans;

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
  const std::int64_t n = 16;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
  const auto velocity = x.cos().neg().mul(y.sin()).unsqueeze(0).unite(std::vector<pluss::Series>{x.sin().mul(y.cos()).unsqueeze(0)}, 0);
  auto start = fluids::make_state(common::SeriesQuantity<common::Speed>::from_si(velocity), common::SeriesQuantity<common::Pressure>::from_si(velocity.select(0, 0).mul(0.0)), grid);
  const auto density = common::ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = common::ScalarQuantity<fluids::KinematicViscosity>::from_si(1e-3);
  start = fluids::project(start, grid, density, common::ScalarQuantity<common::Time>::from_si(1.0)).state;
  fluids::StepOptions options;
  options.rule = fluids::StepRule::Rk3;
  options.guard.enforce = false;
  const auto wall_distance = x.mul(0.0).add(1.0);

  // the k-omega SST model carries two variables: the turbulent kinetic energy k and the specific dissipation omega
  rans::Closure closure;
  closure.model = rans::Model::KOmegaSST;
  auto state = start;
  auto transport = rans::initial_transport(closure, viscosity, state);
  out.writeln("start: mean k ", transport.k.mean().item<double>(), ", mean omega ", transport.omega.mean().item<double>(), ", so nu_t = k/omega is about ", transport.k.mean().item<double>() / transport.omega.mean().item<double>());
  for (int k = 0; k < 60; ++k) {
    const auto step = rans::advance(state, transport, grid, density, viscosity, closure, common::ScalarQuantity<common::Time>::from_si(k * 0.01), common::ScalarQuantity<common::Time>::from_si(0.01), options, {}, wall_distance);
    state = step.flow.state;
    transport = step.transport;
  }
  out.writeln("after 60 steps: mean k ", transport.k.mean().item<double>(), ", mean omega ", transport.omega.mean().item<double>());
  out.writeln("k stays positive: smallest k ", transport.k.min().item<double>(), "; omega smallest ", transport.omega.min().item<double>());
  out.writeln("the model variable the other family would carry (nu~) is ", transport.nu_tilde.defined() ? "defined" : "left undefined");
}
