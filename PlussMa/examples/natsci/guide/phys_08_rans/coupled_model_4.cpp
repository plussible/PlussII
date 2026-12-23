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

  rans::Closure closure;
  const auto transport = rans::initial_transport(closure, viscosity, start);
  const auto zero = common::ScalarQuantity<common::Time>::from_si(0.0), width = common::ScalarQuantity<common::Time>::from_si(0.01);
  // 1. the implicit-explicit rule assumes one viscosity number, which a model that varies in space cannot supply
  fluids::StepOptions imex = options;
  imex.rule = fluids::StepRule::Imex1;
  try {
    (void)rans::advance(start, transport, grid, density, viscosity, closure, zero, width, imex, {}, wall_distance);
  } catch (const pluss::Error &e) {
    out.writeln("Imex1: ", e.message());
  }
  // 2. the transport must belong to the closure: nu~ for Spalart-Allmaras, k and omega for SST. Handing nu~ to the SST model leaves k and omega undefined
  rans::Closure sst;
  sst.model = rans::Model::KOmegaSST;
  try {
    (void)rans::advance(start, transport, grid, density, viscosity, sst, zero, width, options, {}, wall_distance);
    out.writeln("an SA transport accepted by the SST model");
  } catch (const pluss::Error &e) {
    out.writeln("SA transport with the SST closure: ", e.message());
  } catch (const std::exception &e) {
    out.writeln("SA transport with the SST closure raised a ", "non-pluss exception");
  }
}
