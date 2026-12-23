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

// the density profile at time 0.4, by which time the right-running shock has reached the right end of the tube
static pluss::Series density_at_end(const gas::Bounds &rules, const spatial::BoxGrid &grid, std::int64_t n) {
  gas::RunOptions run;
  run.step.rule = gas::Rule::Rk3;
  run.step.flux = gas::FluxScheme::Hllc;
  const auto path = gas::evolve_to(sod_state(grid, n), grid, rules, seconds(0.0), seconds(0.4), {}, run);
  return path.trajectory.state().get<gas::Density>("density").si_value().select(0, -1);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const std::int64_t n = 200;
  const auto grid = spatial::make_box_grid({n}, {metres(1.0 / n)});
  const auto low = gas::slip({0, spatial::Side::Low});

  // a closed right end reflects the shock back into the tube; an outlet with no pressure given extrapolates the gas outward and lets it leave
  const auto closed = density_at_end(gas::bounds(grid, {low, gas::slip({0, spatial::Side::High})}), grid, n);
  const auto open = density_at_end(gas::bounds(grid, {low, gas::outlet({0, spatial::Side::High})}), grid, n);

  out.writeln("   x     density with a closed end   density with an outlet");
  for (std::int64_t i : {120, 150, 170, 180, 190, 199})
    out.writeln(" ", (static_cast<double>(i) + 0.5) / n, "        ", closed.select(0, i).item<double>(), "                    ", open.select(0, i).item<double>());
}
