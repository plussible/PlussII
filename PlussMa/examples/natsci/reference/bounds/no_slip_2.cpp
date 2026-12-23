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
  const auto nu = ScalarQuantity<fluids::KinematicViscosity>::from_si(0.05);
  // a closed square cavity of 16 by 16 cells
  const std::int64_t n = 16;
  const auto grid = spatial::make_box_grid({n, n}, {length(1.0 / n), length(1.0 / n)});
  const auto lid = pair(pluss::series::ones({n}, pluss::ScalarType::Float64), pluss::series::zeros({n}, pluss::ScalarType::Float64));
  const auto bounds = fluids::flow_bounds(grid, {fluids::no_slip(low(0)), fluids::no_slip(high(0)), fluids::no_slip(low(1)), fluids::no_slip(high(1), SeriesQuantity<common::Speed>::from_si(lid))});
  auto st = fluids::make_state(SeriesQuantity<common::Speed>::from_si(pluss::series::zeros({2, n, n}, pluss::ScalarType::Float64)), SeriesQuantity<common::Pressure>::from_si(zero_field(n, n)), grid);
  fluids::StepOptions options;
  options.projection.poisson.solve.max_iterations = 400;
  for (int k = 0; k < 80; ++k) st = fluids::advance(st, grid, bounds, density, nu, seconds(0.0005 * k), seconds(0.0005), options).state;
  const auto ux = st.velocity().si_value().select(0, 0);
  out.writeln("x velocity, top row (middle column) =", flat(ux.select(0, 8).select(0, n - 1)), " bottom row =", flat(ux.select(0, 8).select(0, 0)));
  out.writeln("x velocity down the middle column =", flat(ux.select(0, 8)));
}
