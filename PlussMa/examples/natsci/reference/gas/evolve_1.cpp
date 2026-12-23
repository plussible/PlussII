#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>
#include <utility>

namespace gas = pluss::subsp::natsci::physics::fluids::gas;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace gas = pluss::subsp::natsci::physics::fluids::gas;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto f64 = pluss::ScalarType::Float64;
  const double gamma = 1.4;  // the default ratio of specific heats
  const auto make_grid = [](std::int64_t n, double length) {
    const auto h = ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n));
    return spatial::make_periodic_grid({n}, {h});
  };
  const auto make_box = [](std::int64_t n, double length) {
    const auto h = ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n));
    return spatial::make_box_grid({n}, {h});
  };
  // the cell centres of a one-dimensional grid of the given length
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a one-dimensional gas state from the density, velocity and pressure of every cell (the velocity has one component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p) {
    const auto energy = p.div(gamma - 1.0).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)),
                     SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  };
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  const auto sod_row = [&](const pluss::Series &x) {  // density and pressure of the Sod problem with the diaphragm at 0.5
    const auto left = x.lt(0.5).to(f64);
    return std::make_pair(left.mul(0.875).add(0.125), left.mul(0.9).add(0.1));
  };
  out.print_defaults(PrintOptions{}.sci(6));

  // a density wave advected at 100 m/s in a uniform pressure: rho = 1 + 0.2 sin(2 pi x), u = 100, p = 1e5
  const std::int64_t n = 128;
  const double speed = 100.0, length = 1.0;
  const auto grid = make_grid(n, length);
  const auto x = centres(n, length).mul(2.0 * std::numbers::pi / length);
  const auto rho0 = x.sin().mul(0.2).add(1.0);
  const auto initial = build(grid, rho0, pluss::series::full({n}, speed, f64), pluss::series::full({n}, 1e5, f64));
  const double period = length / speed;
  const double limit = flat(gas::step_limit(initial, grid).si_value())[0];
  const std::int64_t steps = static_cast<std::int64_t>(std::ceil(period / (0.9 * limit)));
  const auto width = ScalarQuantity<common::Time>::from_si(period / static_cast<double>(steps));
  for (const auto recon : {gas::Recon::Minmod, gas::Recon::Weno5}) {
    gas::Options options;
    options.recon = recon;
    const auto path = gas::evolve(initial, grid, seconds(0.0), width, steps, gas::Model{}, options);
    const auto rho = path.trajectory.state().get<gas::Density>("density").si_value();
    const auto last = rho.select(0, rho.size(0) - 1);
    out.writeln("steps =", path.steps, " largest density error after one period =", flat(last.sub(rho0).abs().amax())[0], " mass change =", flat(last.sum().sub(rho.select(0, 0).sum()))[0]);
  }
}
