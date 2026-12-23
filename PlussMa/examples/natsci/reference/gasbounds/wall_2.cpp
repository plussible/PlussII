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
  out.print_defaults(PrintOptions{}.fixed(2));
  // Couette flow: the plate at x = 0 slides along y at 20 m/s, the plate at x = H is at rest, and the gas between them is viscous
  const std::int64_t nx = 8, ny = 4;
  const double height = 0.002, h = height / 8.0;
  const auto grid = spatial::make_box_grid({nx, ny}, {ScalarQuantity<common::Length>::from_si(h), ScalarQuantity<common::Length>::from_si(h)});
  const auto zero = pluss::series::zeros({nx, ny}, f64);
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(pluss::series::full({nx, ny}, 1.2, f64)),
                           SeriesQuantity<gas::MomDensity>::from_si(zero.unsqueeze(0).unite(std::vector<pluss::Series>{zero.unsqueeze(0)}, 0)),
                           SeriesQuantity<gas::EnergyDensity>::from_si(pluss::series::full({nx, ny}, 1e5 / 0.4, f64)), grid);
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  options.step.transport.shear = ScalarQuantity<gas::DynamicViscosity>::from_si(0.02);
  const auto slide = SeriesQuantity<common::Speed>::from_si(pluss::series::make({0.0, 20.0}));
  const auto rules = gas::bounds(grid, {gas::wall(low(0), slide), gas::wall(high(0)), gas::outlet(low(1)), gas::outlet(high(1))});
  const auto path = gas::evolve_to(s, grid, rules, seconds(0.0), seconds(0.0015), gas::Model{}, options);
  const auto de = path.trajectory.state().get<gas::Density>("density").si_value();
  const auto mo = path.trajectory.state().get<gas::MomDensity>("momentum").si_value();
  const std::int64_t last = de.size(0) - 1;
  const auto v = mo.select(0, last).select(0, 1).div(de.select(0, last)).mean({1}, false);
  const auto exact = centres(nx, height).div(height).neg().add(1.0).mul(20.0);
  out.writeln("velocity across the gap =", flat(v));
  out.writeln("linear profile          =", flat(exact));
  // the velocity gradient is taken over two cells, so the cells pair up: compare the mean of each pair with the profile over it
  const auto pairs = v.reshape({nx / 2, 2}).mean({1}, false);
  const auto pair_exact = exact.reshape({nx / 2, 2}).mean({1}, false);
  out.writeln("pair means =", flat(pairs), " profile over the pairs =", flat(pair_exact));
  out.writeln("largest difference of the pair means =", flat(pairs.sub(pair_exact).abs().amax())[0], " steps =", path.steps);
}
