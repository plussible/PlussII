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
  out.print_defaults(PrintOptions{}.sci(4));
  const std::int64_t nx = 8, ny = 8;
  const auto grid = spatial::make_box_grid({nx, ny}, {length(0.125), length(0.125)});
  const auto stream = pair(pluss::series::ones({ny}, pluss::ScalarType::Float64), pluss::series::zeros({ny}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet(low(0), SeriesQuantity<common::Speed>::from_si(stream)), fluids::outlet(high(0), ScalarQuantity<common::Pressure>::from_si(2.0)), fluids::free_slip(low(1)), fluids::free_slip(high(1))});
  const auto st = fluids::make_state(SeriesQuantity<common::Speed>::from_si(pair(pluss::series::ones({nx, ny}, pluss::ScalarType::Float64), zero_field(nx, ny))), SeriesQuantity<common::Pressure>::from_si(pluss::series::full({nx, ny}, 2.0, pluss::ScalarType::Float64)), grid);
  const auto r = fluids::project(st, grid, bounds, density, seconds(0.1));
  out.writeln("largest pressure correction =", flat(r.pressure_correction.si_value().abs().amax())[0], " largest velocity change =", flat(r.state.velocity().si_value().sub(st.velocity().si_value()).abs().amax())[0]);
}
