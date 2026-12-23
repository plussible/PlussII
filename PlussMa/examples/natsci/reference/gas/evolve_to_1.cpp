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
  out.print_defaults(PrintOptions{}.fixed(5));

  // the Sod shock tube in a closed tube: diaphragm at x = 0.5, (rho, u, p) = (1, 0, 1) on the left and (0.125, 0, 0.1) on the right
  const std::int64_t n = 400;
  const auto grid = make_box(n, 1.0);
  const auto x = centres(n, 1.0);
  const auto [rho_sod, p_sod] = sod_row(x);
  const auto tube = build(grid, rho_sod, pluss::series::zeros({n}, f64), p_sod);
  const auto closed = gas::bounds(grid, {gas::slip(low(0)), gas::slip(high(0))});
  const auto at = [&](const pluss::Series &field, double position) {  // the value in the cell nearest a position
    const auto d = x.sub(position).abs();
    const auto pick = d.eq(d.amin()).to(f64);
    return flat(field.mul(pick).sum().div(pick.sum()))[0];
  };
  gas::RunOptions options;
  options.step.flux = gas::FluxScheme::Hllc;
  options.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(tube, grid, closed, seconds(0.0), seconds(0.2), gas::Model{}, options);
  const auto rho = path.trajectory.state().get<gas::Density>("density").si_value();
  const auto mom = path.trajectory.state().get<gas::MomDensity>("momentum").si_value();
  const auto energy = path.trajectory.state().get<gas::EnergyDensity>("energy").si_value();
  const std::int64_t last = rho.size(0) - 1;
  const auto r = rho.select(0, last), m = mom.select(0, last).select(0, 0), e = energy.select(0, last);
  const auto u = m.div(r), p = e.sub(m.mul(u).mul(0.5)).mul(0.4);
  out.writeln("steps =", path.steps, " flux evaluations =", path.flux_evaluations);
  out.writeln("at x = 0.77: density =", at(r, 0.77), " velocity =", at(u, 0.77), " pressure =", at(p, 0.77));
  out.writeln("exact:       density = 0.26557  velocity = 0.92745  pressure = 0.30313");
}
