#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>
#include <cmath>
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
  const auto length = [](double v) { return ScalarQuantity<common::Length>::from_si(v); };
  const auto low = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::Low}; };
  const auto high = [](std::int64_t axis) { return spatial::Face{axis, spatial::Side::High}; };
  const auto zero_field = [](std::int64_t nx, std::int64_t ny) { return pluss::series::zeros({nx, ny}, pluss::ScalarType::Float64); };
  out.print_defaults(PrintOptions{}.fixed(3));

  // a closed square cavity of 16 by 16 cells
  const std::int64_t n = 16;
  const auto grid = spatial::make_box_grid({n, n}, {length(1.0 / n), length(1.0 / n)});
  const auto lid = pair(pluss::series::ones({n}, pluss::ScalarType::Float64), pluss::series::zeros({n}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::no_slip(high(0)), fluids::no_slip(low(1)), fluids::no_slip(high(1), SeriesQuantity<common::Speed>::from_si(lid))});
  const auto still = bounds.zeroed();
  out.writeln("kind of the lid before =", bounds.at(1, spatial::Side::High).kind() == fluids::FlowKind::NoSlip, " after =", still.at(1, spatial::Side::High).kind() == fluids::FlowKind::NoSlip);
  const auto probe = SeriesQuantity<common::Speed>::from_si(pluss::series::zeros({2, n, n}, pluss::ScalarType::Float64));
  const auto st = fluids::make_state(probe, SeriesQuantity<common::Pressure>::from_si(zero_field(n, n)), grid);
  const auto a = fluids::mom_rate(st, grid, bounds, density, ScalarQuantity<fluids::KinematicViscosity>::from_si(0.05)).si_value();
  const auto b = fluids::mom_rate(st, grid, still, density, ScalarQuantity<fluids::KinematicViscosity>::from_si(0.05)).si_value();
  out.writeln("largest acceleration with the lid =", flat(a.abs().amax())[0], " without =", flat(b.abs().amax())[0]);
}
