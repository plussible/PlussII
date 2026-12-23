#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace les = pluss::subsp::natsci::physics::fluids::les;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace fluids = pluss::subsp::natsci::physics::fluids;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const double two_pi = 2.0 * std::numbers::pi;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.1);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  // an n x n periodic box of side 2 pi
  const auto periodic = [&](std::int64_t n) {
    const auto h = ScalarQuantity<common::Length>::from_si(two_pi / static_cast<double>(n));
    return spatial::make_periodic_grid({n, n}, {h, h});
  };
  // the cell-centre coordinate along one axis, expanded over the grid
  const auto coordinate = [](const spatial::PeriodicGrid &grid, std::int64_t axis) {
    const std::int64_t n = grid.shape()[static_cast<std::size_t>(axis)];
    std::vector<std::int64_t> view(2, 1);
    view[static_cast<std::size_t>(axis)] = n;
    return pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(grid.spacing(axis).si_value()).reshape(view).expand(grid.shape(), true);
  };
  // the Taylor-Green vortex, an exact solution of the two-dimensional equations: u = -cos x sin y, v = sin x cos y, decaying as exp(-2 nu t)
  const auto vortex = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
    const double decay = std::exp(-2.0 * nu * t);
    const auto u = x.cos().neg().mul(y.sin()).mul(decay);
    const auto v = x.sin().mul(y.cos()).mul(decay);
    return u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);
  };
  const auto speed = [](const pluss::Series &s) { return SeriesQuantity<common::Speed>::from_si(s); };
  const auto pressure = [](const pluss::Series &s) { return SeriesQuantity<common::Pressure>::from_si(s); };
  // the vortex as a flow state, with zero pressure
  const auto start = [&](const spatial::PeriodicGrid &grid, double nu, double t) {
    const auto u = vortex(grid, nu, t);
    return fluids::make_state(speed(u), pressure(u.select(0, 0).mul(0.0)), grid);
  };
  out.print_defaults(PrintOptions{}.sci(5));
  const auto grid = periodic(32);
  const auto x = coordinate(grid, 0), y = coordinate(grid, 1);
  // a field with many scales: a sum of modes of wavenumber 1, 3, 7 and 11 with shifted phases
  pluss::Series u = pluss::series::zeros_like(x), v = pluss::series::zeros_like(x);
  for (const double k : {1.0, 3.0, 7.0, 11.0}) {
    u = u.add(y.mul(k).add(k * k).sin().mul(x.mul(k + 1.0).cos()).div(k));
    v = v.add(x.mul(k).sub(0.3 * k).cos().mul(y.mul(k + 2.0).sin()).div(k));
  }
  const auto st = fluids::make_state(speed(u.unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0)), pressure(x.mul(0.0)), grid);
  les::Closure clipped, free;
  clipped.model = free.model = les::Model::DynamicSmagorinsky;
  free.clip = false;
  clipped.local_average = free.local_average = true;
  const auto a = les::eddy_viscosity(st, grid, clipped).si_value();
  const auto b = les::eddy_viscosity(st, grid, free).si_value();
  out.writeln("clipped: smallest =", flat(a.amin())[0], " largest =", flat(a.amax())[0]);
  out.writeln("free   : smallest =", flat(b.amin())[0], " largest =", flat(b.amax())[0]);
}
