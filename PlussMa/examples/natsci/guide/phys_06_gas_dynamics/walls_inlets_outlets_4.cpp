#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace spatial = common::spatial;
namespace gas = natsci::physics::fluids::gas;

static common::ScalarQuantity<common::Length> metres(double v) { return common::ScalarQuantity<common::Length>::from_si(v); }
static common::ScalarQuantity<common::Time> seconds(double v) { return common::ScalarQuantity<common::Time>::from_si(v); }

static gas::State sod_state(const spatial::BoxGrid &grid, std::int64_t n) {
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).div(static_cast<double>(n));
  const auto left = x.lt(0.5);
  const auto rho = pluss::series::where(left, pluss::series::full_like(x, 1.0), pluss::series::full_like(x, 0.125));
  const auto p = pluss::series::where(left, pluss::series::full_like(x, 1.0), pluss::series::full_like(x, 0.1));
  return gas::make(common::SeriesQuantity<gas::Density>::from_si(rho),
                   common::SeriesQuantity<gas::MomDensity>::from_si(pluss::series::zeros({1, n}, pluss::ScalarType::Float64)),
                   common::SeriesQuantity<gas::EnergyDensity>::from_si(p.div(0.4)), grid);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const std::int64_t n = 8;
  const auto grid = spatial::make_box_grid({n}, {metres(0.1)});
  const auto ones = pluss::series::ones({n}, pluss::ScalarType::Float64);
  const auto outlet_pressure = common::SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, 1.0, pluss::ScalarType::Float64));
  const auto rules = gas::bounds(grid, {gas::slip({0, spatial::Side::Low}), gas::outlet({0, spatial::Side::High}, outlet_pressure)});
  // a stream that leaves through the outlet is fine; one that comes in through it is refused
  for (double u : {0.1, -0.1}) {
    const auto state = gas::make(common::SeriesQuantity<gas::Density>::from_si(ones), common::SeriesQuantity<gas::MomDensity>::from_si(ones.mul(u).unsqueeze(0)),
                                 common::SeriesQuantity<gas::EnergyDensity>::from_si(ones.div(0.4).add(0.5 * u * u)), grid);
    try {
      (void)gas::rate(state, grid, rules);
      out.writeln("speed ", u, ": accepted");
    } catch (const pluss::Error &e) {
      out.writeln("speed ", u, ": ", e.message());
    }
  }
  // every face of the box needs a rule: leaving the right end out is an error, not an open end
  try {
    (void)gas::bounds(grid, {gas::slip({0, spatial::Side::Low})});
  } catch (const pluss::Error &e) {
    out.writeln("one face only: ", e.message());
  }
}
