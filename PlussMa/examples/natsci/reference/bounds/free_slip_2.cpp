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
  out.print_defaults(PrintOptions{}.fixed(4));
  const std::int64_t nx = 4, ny = 32;
  const auto grid = spatial::make_box_grid({nx, ny}, {length(0.25), length(1.0 / ny)});
  const auto y = pluss::series::arange(0, ny, 1, pluss::ScalarType::Float64).add(0.5).div(static_cast<double>(ny));
  const auto ux = y.mul(pluss::series::full_like(y, 2.0).sub(y)).reshape({1, ny}).expand({nx, ny}, true);
  const auto u = SeriesQuantity<common::Speed>::from_si(pair(ux, pluss::series::zeros_like(ux)));
  const auto bounds = fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::no_slip(high(0)), fluids::no_slip(low(1)), fluids::free_slip(high(1))});
  const auto w = fluids::vort(u, grid, bounds).si_value().select(0, 2);
  out.writeln("vorticity, first row =", flat(w.select(0, 0)), " last row =", flat(w.select(0, ny - 1)));
  out.writeln("exact 2y - 2 at the first and last cell centres =", 2.0 * (0.5 / ny) - 2.0, 2.0 * (1.0 - 0.5 / ny) - 2.0);
}
