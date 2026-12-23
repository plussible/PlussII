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
  const auto grid = spatial::make_box_grid({6, 6, 6}, {length(0.1), length(0.1), length(0.1)});
  std::vector<fluids::FlowBound> rules;
  for (std::int64_t axis = 0; axis < 3; ++axis) {
    rules.push_back(fluids::no_slip(low(axis)));
    rules.push_back(fluids::free_slip(high(axis)));
  }
  const auto bounds = fluids::flow_bounds(grid, rules);
  out.writeln("dim =", bounds.dim(), " faces =", rules.size(), " last rule:", kind_name(bounds.at(2, spatial::Side::High).kind()));
}
