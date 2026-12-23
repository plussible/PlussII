#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace spatial = common::spatial;
namespace gas = natsci::physics::fluids::gas;

static common::ScalarQuantity<common::Length> metres(double v) { return common::ScalarQuantity<common::Length>::from_si(v); }
static common::ScalarQuantity<common::Time> seconds(double v) { return common::ScalarQuantity<common::Time>::from_si(v); }

// the Sod tube: gas at rest, density 1 and pressure 1 on the left half, density 0.125 and pressure 0.1 on the right half
static gas::State sod_state(const spatial::BoxGrid &grid, std::int64_t n) {
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).div(static_cast<double>(n));
  const auto left = x.lt(0.5);
  const auto rho = pluss::series::where(left, pluss::series::full_like(x, 1.0), pluss::series::full_like(x, 0.125));
  const auto p = pluss::series::where(left, pluss::series::full_like(x, 1.0), pluss::series::full_like(x, 0.1));
  const auto momentum = pluss::series::zeros({1, n}, pluss::ScalarType::Float64);  // [component, cell]
  return gas::make(common::SeriesQuantity<gas::Density>::from_si(rho), common::SeriesQuantity<gas::MomDensity>::from_si(momentum),
                   common::SeriesQuantity<gas::EnergyDensity>::from_si(p.div(0.4)), grid);  // E = p / (gamma - 1) for a gas at rest
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  const std::int64_t n = 200;
  const auto grid = spatial::make_box_grid({n}, {metres(1.0 / n)});  // the grid takes the width of one cell, not the length of the tube
  const auto state = sod_state(grid, n);
  // closed ends: a slip wall reflects the gas but lets it slide, which is all a one-dimensional tube needs
  const auto rules = gas::bounds(grid, {gas::slip({0, spatial::Side::Low}), gas::slip({0, spatial::Side::High})});

  gas::RunOptions run;
  run.step.rule = gas::Rule::Rk3;
  run.step.recon = gas::Recon::Minmod;
  run.step.flux = gas::FluxScheme::Hllc;
  const auto path = gas::evolve_to(state, grid, rules, seconds(0.0), seconds(0.2), {}, run);
  const auto &record = path.trajectory.state();
  const auto rho = record.get<gas::Density>("density").si_value().select(0, -1);
  const auto end = gas::make(common::SeriesQuantity<gas::Density>::from_si(rho), common::SeriesQuantity<gas::MomDensity>::from_si(record.get<gas::MomDensity>("momentum").si_value().select(0, -1)),
                             common::SeriesQuantity<gas::EnergyDensity>::from_si(record.get<gas::EnergyDensity>("energy").si_value().select(0, -1)), grid);
  const auto u = gas::velocity(end, grid).si_value().select(0, 0);
  const auto p = gas::pressure(end, grid).si_value();

  out.writeln("steps taken: ", path.steps, ", flux evaluations: ", path.flux_evaluations);
  out.writeln("mass at the start ", state.density().si_value().sum().item<double>() / n, ", mass at t = 0.2 ", rho.sum().item<double>() / n);
  out.writeln("   x     density  velocity  pressure");
  for (std::int64_t i : {20, 60, 100, 110, 130, 150, 170, 190}) {
    out.writeln(" ", (static_cast<double>(i) + 0.5) / n, "  ", rho.select(0, i).item<double>(), "  ", u.select(0, i).item<double>(), "  ", p.select(0, i).item<double>());
  }
}
