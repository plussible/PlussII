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
  out.print_defaults(PrintOptions{}.fixed(1));

  const auto kind_name = [](fluids::FlowKind k) { return k == fluids::FlowKind::NoSlip ? "no slip" : k == fluids::FlowKind::FreeSlip ? "free slip" : k == fluids::FlowKind::Inlet ? "inlet" : "outlet"; };
  const auto grid = spatial::make_box_grid({8, 8}, {length(0.125), length(0.125)});
  const auto stream = pair(pluss::series::ones({8}, pluss::ScalarType::Float64), pluss::series::zeros({8}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::no_slip(high(1)), fluids::outlet(high(0)), fluids::inlet(low(0), SeriesQuantity<common::Speed>::from_si(stream)), fluids::no_slip(low(1))});
  out.writeln("dim =", bounds.dim());
  for (std::int64_t axis = 0; axis < 2; ++axis)
    for (const auto side : {spatial::Side::Low, spatial::Side::High})
      out.writeln("axis", axis, side == spatial::Side::Low ? "low :" : "high:", kind_name(bounds.at(axis, side).kind()));
}
