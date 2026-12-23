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
  const std::int64_t n = 32;
  const auto h = ScalarQuantity<common::Length>::from_si(1.0 / n);
  const auto grid = spatial::make_periodic_grid({n, n}, {h, h});
  const auto y = pluss::series::arange(0, n, 1, f64).add(0.5).div(static_cast<double>(n)).reshape({1, n}).expand({n, n}, true);
  const auto u = y.mul(2.0 * std::numbers::pi).sin().mul(10.0);
  const auto rho = pluss::series::ones({n, n}, f64);
  const auto mom = u.unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros({n, n}, f64).unsqueeze(0)}, 0);
  const auto energy = pluss::series::full({n, n}, 1e5 / 0.4, f64).add(rho.mul(u).mul(u).mul(0.5));
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(mom), SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  gas::Transport transport;
  transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(0.01);
  const auto tau = gas::stress(s, grid, transport).si_value();
  const auto exact = y.mul(2.0 * std::numbers::pi).cos().mul(20.0 * std::numbers::pi * 0.01);
  out.writeln("shape =", tau.sizes(), " largest difference of tau_xy from 20 pi mu cos(2 pi y) =", flat(tau.select(0, 0).select(0, 1).sub(exact).abs().amax())[0]);
  out.writeln("largest tau_xx =", flat(tau.select(0, 0).select(0, 0).abs().amax())[0]);
}
