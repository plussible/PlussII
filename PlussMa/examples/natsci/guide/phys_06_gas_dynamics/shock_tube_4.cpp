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
  // the grid takes the width of one cell. Passing the length of the tube instead makes every cell a metre wide
  const auto wrong = spatial::make_box_grid({n}, {metres(1.0)});
  const auto right = spatial::make_box_grid({n}, {metres(1.0 / n)});
  out.writeln("step limit with the tube length given as the spacing: ", gas::step_limit(sod_state(wrong, n), wrong).si_value().item<double>(), " s");
  out.writeln("step limit with the cell width given:                 ", gas::step_limit(sod_state(right, n), right).si_value().item<double>(), " s");
  gas::RunOptions run;
  run.step.flux = gas::FluxScheme::Hllc;
  for (const auto *grid : {&wrong, &right}) {
    const auto rules = gas::bounds(*grid, {gas::slip({0, spatial::Side::Low}), gas::slip({0, spatial::Side::High})});
    const auto path = gas::evolve_to(sod_state(*grid, n), *grid, rules, seconds(0.0), seconds(0.2), {}, run);
    out.writeln("steps needed to reach t = 0.2: ", path.steps);
  }
}
