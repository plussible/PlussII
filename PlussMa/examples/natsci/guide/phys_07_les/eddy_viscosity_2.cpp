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

static fluids::IncompressibleState make(const spatial::PeriodicGrid &grid, const pluss::Series &u, const pluss::Series &v) {
  const auto velocity = u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
  return fluids::make_state(common::SeriesQuantity<common::Speed>::from_si(velocity), common::SeriesQuantity<common::Pressure>::from_si(u.mul(0.0)), grid);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(3).with_sep(""));
  const std::int64_t n = 32;
  const auto h = common::ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
  const auto zero = x.mul(0.0);

  // two flows: a pure shear u = sin y, which is all velocity gradient in one direction, and the Taylor-Green vortex, a smooth flow of strain and rotation
  const auto shear = make(grid, y.sin(), zero);
  const auto vortex = make(grid, x.cos().neg().mul(y.sin()), x.sin().mul(y.cos()));
  const struct { const char *name; les::Model model; } models[] = {{"Smagorinsky", les::Model::Smagorinsky}, {"WALE", les::Model::Wale}, {"dynamic Smagorinsky", les::Model::DynamicSmagorinsky}};
  out.writeln("largest eddy viscosity of each model");
  out.writeln("                      pure shear   Taylor-Green vortex");
  for (const auto &m : models) {
    les::Closure closure;
    closure.model = m.model;
    out.writeln(m.name, ":  ", les::eddy_viscosity(shear, grid, closure).si_value().max().item<double>(), "   ", les::eddy_viscosity(vortex, grid, closure).si_value().max().item<double>());
  }
}
