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
  const auto rule = fluids::free_slip(high(1));
  out.writeln("axis =", rule.face().axis, " high side =", rule.face().side == spatial::Side::High, " free slip =", rule.kind() == fluids::FlowKind::FreeSlip);
}
