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
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  // a closed or open tube of the given length, as a one-dimensional box grid of n cells
  const auto tube = [](std::int64_t n, double length) { return spatial::make_box_grid({n}, {ScalarQuantity<common::Length>::from_si(length / static_cast<double>(n))}); };
  const auto centres = [&](std::int64_t n, double length) { return pluss::series::arange(0, n, 1, f64).add(0.5).mul(length / static_cast<double>(n)); };
  // a gas state in a tube from the density, velocity and pressure of every cell (one velocity component)
  const auto build = [&](const auto &grid, const pluss::Series &rho, const pluss::Series &u, const pluss::Series &p, const gas::Model &model = {}) {
    const auto energy = p.div(model.gamma - 1.0).add(rho.mul(u).mul(u).mul(0.5));
    return gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(rho.mul(u).unsqueeze(0)), SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid, model);
  };
  // the density, velocity and pressure on the one-cell face of a tube
  const auto face_state = [&](double rho, double u, double p) {
    return gas::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({}, rho, f64)), SeriesQuantity<common::Speed>::from_si(pluss::series::make({u})), SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, p, f64)));
  };
  // the largest departure of the pressure from p0, as a fraction of p0
  const auto departure = [&](const gas::State &s, const auto &grid, double p0) { return flat(gas::pressure(s, grid).si_value().sub(p0).abs().amax().div(p0))[0]; };
  // the Gaussian pressure pulse of 1% at the middle of a tube of length 1 with the density of an isentropic compression
  const auto pulse = [&](const auto &grid, std::int64_t n) {
    const auto x = centres(n, 1.0);
    const auto p = x.sub(0.5).div(0.05).square().neg().exp().mul(0.01).add(1.0).mul(1e5);
    const auto rho = p.div(1e5).pow(1.0 / 1.4).mul(1.2);
    return build(grid, rho, pluss::series::zeros({n}, f64), p);
  };
  out.print_defaults(PrintOptions{}.fixed(1));
  // a hot wall that slides: the lower wall at 400 K, once at rest and once sliding at 20 m/s along x
  const std::int64_t n = 8;
  const auto grid = spatial::make_box_grid({n, n}, {ScalarQuantity<common::Length>::from_si(0.001), ScalarQuantity<common::Length>::from_si(0.001)});
  const auto zero = pluss::series::zeros({n, n}, f64);
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(pluss::series::full({n, n}, 1.2, f64)),
                           SeriesQuantity<gas::MomDensity>::from_si(zero.unsqueeze(0).unite(std::vector<pluss::Series>{zero.unsqueeze(0)}, 0)),
                           SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::full({n, n}, 1e5 / 0.4, f64)), grid);
  gas::Options options;
  options.transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(0.02);
  options.transport.heat = ScalarQuantity<gas::ThermalConductivity>::from_si(0.0253);
  const auto hot = SeriesQuantity<common::Temperature>::from_si(pluss::series::full({}, 400.0, f64));
  const auto slide = SeriesQuantity<common::Speed>::from_si(pluss::series::make({20.0, 0.0}));
  const auto sides = [&](const gas::Bound &lower) { return gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0)), lower, gas::wall(high(1))}); };
  const auto still = gas::rate(s, grid, sides(gas::wall_temp(low(1), hot)), gas::Model{}, options);
  const auto moving = gas::rate(s, grid, sides(gas::wall_temp(low(1), hot, slide)), gas::Model{}, options);
  out.writeln("energy rate of the first row: wall at rest =", flat(still.energy.si_value().select(0, 3).select(0, 0))[0], " sliding wall =", flat(moving.energy.si_value().select(0, 3).select(0, 0))[0]);
  out.writeln("difference =", flat(moving.energy.si_value().select(0, 3).select(0, 0).sub(still.energy.si_value().select(0, 3).select(0, 0)))[0], " mu U^2 / h^2 =", 0.02 * 400.0 / (0.001 * 0.001));
}
