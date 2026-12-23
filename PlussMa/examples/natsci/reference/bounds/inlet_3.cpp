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
  out.print_defaults(PrintOptions{}.sci(3));
  const std::int64_t nx = 8, ny = 16;
  const auto grid = spatial::make_box_grid({nx, ny}, {length(1.0 / nx), length(1.0 / ny)});
  const auto y = pluss::series::arange(0, ny, 1, pluss::ScalarType::Float64).add(0.5).div(static_cast<double>(ny));
  const auto parabola = y.mul(pluss::series::ones_like(y).sub(y)).mul(4.0);
  const auto bounds = fluids::flow_bounds(grid, {fluids::inlet(low(0), SeriesQuantity<common::Speed>::from_si(pair(parabola, pluss::series::zeros_like(parabola)))), fluids::outlet(high(0)), fluids::no_slip(low(1)), fluids::no_slip(high(1))});
  const auto ux = parabola.reshape({1, ny}).expand({nx, ny}, true);
  const auto u = SeriesQuantity<common::Speed>::from_si(pair(ux, pluss::series::zeros_like(ux)));
  const auto r = fluids::div_report(u, grid, bounds);
  out.writeln("largest divergence =", flat(r.max_abs.si_value()), " mean =", flat(r.mean.si_value()));
}
