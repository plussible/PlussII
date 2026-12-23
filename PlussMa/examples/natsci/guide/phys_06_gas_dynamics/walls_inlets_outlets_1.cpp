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

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  gas::Model model;  // dimensionless gas: gamma 1.4 and a gas constant of 1, so that T = p / rho
  model.gas_constant = common::ScalarQuantity<gas::SpecificGasConstant>::from_si(1.0);

  // a stream of density 1, speed -1 (towards the wall at x = 0) and pressure 1
  const std::int64_t n = 400;
  const auto grid = spatial::make_box_grid({n}, {metres(1.0 / n)});
  const auto ones = pluss::series::ones({n}, pluss::ScalarType::Float64);
  const auto stream = gas::make(common::SeriesQuantity<gas::Density>::from_si(ones),
                                common::SeriesQuantity<gas::MomDensity>::from_si(ones.neg().unsqueeze(0)),
                                common::SeriesQuantity<gas::EnergyDensity>::from_si(ones.div(0.4).add(0.5)),  // p/(gamma-1) + rho u^2 / 2
                                grid, model);
  // the wall at x = 0 is closed; the stream keeps arriving from x = 1
  const auto inflow = gas::primitive(common::SeriesQuantity<gas::Density>::from_si(pluss::series::full({}, 1.0, pluss::ScalarType::Float64)),
                                     common::SeriesQuantity<common::Speed>::from_si(pluss::series::make({-1.0}, pluss::ScalarType::Float64)),
                                     common::SeriesQuantity<common::Pressure>::from_si(pluss::series::full({}, 1.0, pluss::ScalarType::Float64)));
  const auto rules = gas::bounds(grid, {gas::wall({0, spatial::Side::Low}), gas::fixed({0, spatial::Side::High}, inflow)});

  gas::RunOptions run;
  run.step.rule = gas::Rule::Rk3;
  run.step.flux = gas::FluxScheme::Hllc;
  run.step.recon = gas::Recon::Mc;
  const double stop = 0.3;
  const auto path = gas::evolve_to(stream, grid, rules, seconds(0.0), seconds(stop), model, run);
  const auto &record = path.trajectory.state();
  const auto end = gas::make(common::SeriesQuantity<gas::Density>::from_si(record.get<gas::Density>("density").si_value().select(0, -1)),
                             common::SeriesQuantity<gas::MomDensity>::from_si(record.get<gas::MomDensity>("momentum").si_value().select(0, -1)),
                             common::SeriesQuantity<gas::EnergyDensity>::from_si(record.get<gas::EnergyDensity>("energy").si_value().select(0, -1)), grid, model);
  const auto rho = end.density().si_value();
  const auto u = gas::velocity(end, grid).si_value().select(0, 0);
  const auto p = gas::pressure(end, grid, model).si_value();
  const auto T = gas::temperature(end, grid, model).si_value();
  const auto c = gas::sound(end, grid, model).si_value();

  out.writeln("after ", stop, " the gas next to the wall (cells 0 and 50) and far from it (cell 380):");
  for (std::int64_t i : {0, 50, 380})
    out.writeln("  cell ", i, ": density ", rho.select(0, i).item<double>(), ", speed ", u.select(0, i).item<double>(), ", pressure ", p.select(0, i).item<double>(),
                ", temperature ", T.select(0, i).item<double>(), ", sound speed ", c.select(0, i).item<double>());

  // the reflected shock is where the density jumps from the plateau to the stream's value; its speed follows from the jump conditions
  // relative to the stream the shock moves at (gamma+1)/4 + sqrt(((gamma+1)/4)^2 + c^2) for a closing speed of 1; the wall sees that minus the closing speed
  const double speed = 0.6 + std::sqrt(0.36 + 1.4) - 1.0;
  std::int64_t front = 0;
  for (std::int64_t i = 0; i < n; ++i)
    if (rho.select(0, i).item<double>() < 1.5) { front = i; break; }
  out.writeln("exact shock speed ", speed, ", exact position ", speed * stop, ", computed position (density crosses 1.5) ", (static_cast<double>(front) + 0.5) / n);
  const double rho_behind = (speed + 1.0) / speed;
  out.writeln("exact density behind the shock ", rho_behind, ", exact pressure behind it ", 1.0 + (speed + 1.0));
}
