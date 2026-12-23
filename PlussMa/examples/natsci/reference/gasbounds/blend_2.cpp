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
  const std::int64_t n = 8;
  const auto grid = spatial::make_box_grid({n, n}, {ScalarQuantity<common::Length>::from_si(0.125), ScalarQuantity<common::Length>::from_si(0.125)});
  const auto rho = pluss::series::full({n, n}, 1.2, f64);
  const auto mom = rho.mul(50.0).unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros({n, n}, f64).unsqueeze(0)}, 0);
  const auto energy = pluss::series::full({n, n}, 1e5 / 0.4, f64).add(rho.mul(1250.0));
  const auto s = gas::make(SeriesQuantity<gas::Density>::from_si(rho), SeriesQuantity<gas::MomDensity>::from_si(mom), SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
  const auto stream = gas::primitive(SeriesQuantity<gas::Density>::from_si(pluss::series::full({n}, 1.2, f64)),
                                     SeriesQuantity<common::Speed>::from_si(pluss::series::full({n}, 50.0, f64).unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros({n}, f64).unsqueeze(0)}, 0)),
                                     SeriesQuantity<common::Pressure>::from_si(pluss::series::full({n}, 1e5, f64)));
  const auto lower = centres(n, 1.0).lt(0.5);
  const auto rules = gas::bounds(grid, {gas::blend(lower, gas::fixed(low(0), stream), gas::slip(low(0))), gas::outlet(high(0)), gas::slip(low(1)), gas::slip(high(1))});
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(s, grid, rules, seconds(0.0), seconds(0.0005), gas::Model{}, options);
  const auto mo = path.trajectory.state().get<gas::MomDensity>("momentum").si_value();
  const auto de = path.trajectory.state().get<gas::Density>("density").si_value();
  const std::int64_t last = de.size(0) - 1;
  const auto u = mo.select(0, last).select(0, 0).div(de.select(0, last));
  out.writeln("velocity of the first column =", flat(u.select(0, 0)));
}
