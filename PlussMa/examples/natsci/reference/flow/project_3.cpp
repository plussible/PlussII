#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
#include <numbers>
#include <vector>

namespace fluids = pluss::subsp::natsci::physics::fluids;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  namespace common = pluss::subsp::natsci::common;
  namespace spatial = common::spatial;
  using common::ScalarQuantity;
  using common::SeriesQuantity;
  const auto flat = [](const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); };
  const auto density = ScalarQuantity<fluids::Density>::from_si(1.0);
  const auto seconds = [](double v) { return ScalarQuantity<common::Time>::from_si(v); };
  const auto pair = [](const pluss::Series &a, const pluss::Series &b) { return a.unsqueeze(0).unite(std::vector<pluss::Series>{b.unsqueeze(0)}, 0); };
  // a channel 1 long and 1 high with walls at the bottom and the top, driven by a steady body acceleration g; the discrete equilibrium is a parabola in y
  const std::int64_t nx = 10, ny = 16;
  const double nu = 0.2, g = 0.8, hy = 1.0 / ny, mid = 0.5 * (ny - 1), curve = hy * hy / (2.0 * nu);
  const double peak = 0.5 * curve * ((mid + 1.0) * (mid + 1.0) + mid * mid);
  const auto viscosity = ScalarQuantity<fluids::KinematicViscosity>::from_si(nu);
  const auto grid = spatial::make_box_grid({nx, ny}, {ScalarQuantity<common::Length>::from_si(1.0 / nx), ScalarQuantity<common::Length>::from_si(hy)});
  const auto j = pluss::series::arange(0, ny, 1, pluss::ScalarType::Float64);
  const auto profile = j.sub(mid).square().mul(-curve).add(peak).mul(g);
  const auto ux = profile.reshape({1, ny}).expand({nx, ny}, true);
  const auto velocity = pair(ux, pluss::series::zeros_like(ux));
  const auto state = fluids::make_state(SeriesQuantity<common::Speed>::from_si(velocity), SeriesQuantity<common::Pressure>::from_si(pluss::series::zeros_like(ux)), grid);
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet({0, spatial::Side::Low}, SeriesQuantity<common::Speed>::from_si(pair(profile, pluss::series::zeros_like(profile)))),
                                                 fluids::outlet({0, spatial::Side::High}),
                                                 fluids::no_slip({1, spatial::Side::Low}),
                                                 fluids::no_slip({1, spatial::Side::High})});
  const auto push = pair(pluss::series::full_like(ux, g), pluss::series::zeros_like(ux));
  const fluids::BodyFn body = [push](ScalarQuantity<common::Time>, const fluids::IncompressibleState &) { return SeriesQuantity<common::Acceleration>::from_si(push); };
  out.print_defaults(PrintOptions{}.sci(3));
  const auto closed = spatial::make_box_grid({8, 12}, {ScalarQuantity<common::Length>::from_si(1.0 / 8), ScalarQuantity<common::Length>::from_si(1.0 / 12)});
  const auto walls = fluids::flow_bounds(closed, {fluids::no_slip({0, spatial::Side::Low}), fluids::no_slip({0, spatial::Side::High}), fluids::no_slip({1, spatial::Side::Low}), fluids::no_slip({1, spatial::Side::High})});
  const auto x = pluss::series::arange(0, 8, 1, pluss::ScalarType::Float64).add(0.5).div(8.0).reshape({8, 1}).expand({8, 12}, true);
  const auto y = pluss::series::arange(0, 12, 1, pluss::ScalarType::Float64).add(0.5).div(12.0).reshape({1, 12}).expand({8, 12}, true);
  const auto u = pair(x.mul(y), x.square().sub(y));
  const auto st = fluids::make_state(SeriesQuantity<common::Speed>::from_si(u), SeriesQuantity<common::Pressure>::from_si(pluss::series::zeros({8, 12}, pluss::ScalarType::Float64)), closed);
  fluids::ProjectionOptions options;
  options.poisson.solve.max_iterations = 800;
  options.poisson.solve.absolute_tolerance = 1e-12;
  options.poisson.solve.relative_tolerance = 1e-12;
  options.poisson.solve.check_interval = 1;
  options.poisson.mean_tolerance = 1e-12;
  const auto r = fluids::project(st, closed, walls, density, seconds(0.1), options);
  out.writeln("divergence before =", flat(r.before.max_abs.si_value()), " after =", flat(r.after.max_abs.si_value()), " converged =", flat(r.converged.to(pluss::ScalarType::Float64)));
}
