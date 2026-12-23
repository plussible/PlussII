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
  const std::int64_t n = 200;
  const auto grid = spatial::make_box_grid({n}, {metres(1.0 / n)});
  const auto rules = gas::bounds(grid, {gas::slip({0, spatial::Side::Low}), gas::slip({0, spatial::Side::High})});
  const auto state = sod_state(grid, n);
  const double limit = gas::step_limit(state, grid).si_value().item<double>();
  out.writeln("the stable step for this gas is ", limit, " s");
  // a fixed step wider than the stability limit is refused rather than run
  try {
    (void)gas::step(state, grid, rules, seconds(0.01));
  } catch (const pluss::Error &e) {
    out.writeln("a step of 0.01 s: ", e.message());
  }
  // a step inside the limit goes through, and reports the limit it was checked against
  const auto result = gas::step(state, grid, rules, seconds(0.5 * limit));
  out.writeln("a step of half the limit succeeds; the limit it reports is ", result.limit.si_value().item<double>(), " s, in ", result.flux_evaluations, " flux evaluations");
}
