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
static pluss::Series scalar(double v) { return pluss::series::full({}, v, pluss::ScalarType::Float64); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  gas::Model model;  // dimensionless gas, T = p / rho
  model.gas_constant = common::ScalarQuantity<gas::SpecificGasConstant>::from_si(1.0);
  const double gamma = model.gamma, total_temperature = 1.0, total_pressure = 1.2, exit_pressure = 1.0;

  // a duct that holds gas at rest at the exit pressure, an inlet fed from a reservoir (total conditions) at its left end and a pressure outlet at its right end
  const std::int64_t n = 100;
  const auto grid = spatial::make_box_grid({n}, {metres(1.0 / n)});
  const auto ones = pluss::series::ones({n}, pluss::ScalarType::Float64);
  const auto rest = gas::make(common::SeriesQuantity<gas::Density>::from_si(ones), common::SeriesQuantity<gas::MomDensity>::from_si(pluss::series::zeros({1, n}, pluss::ScalarType::Float64)),
                              common::SeriesQuantity<gas::EnergyDensity>::from_si(ones.div(gamma - 1.0)), grid, model);
  const auto rules = gas::bounds(grid, {gas::inlet({0, spatial::Side::Low}, common::SeriesQuantity<common::Temperature>::from_si(scalar(total_temperature)),
                                                  common::SeriesQuantity<common::Pressure>::from_si(scalar(total_pressure)), pluss::series::make({1.0}, pluss::ScalarType::Float64)),
                                       gas::outlet({0, spatial::Side::High}, common::SeriesQuantity<common::Pressure>::from_si(scalar(exit_pressure)))});

  gas::RunOptions run;
  run.step.rule = gas::Rule::Rk3;
  run.step.flux = gas::FluxScheme::Hllc;
  run.step.recon = gas::Recon::Mc;
  const auto path = gas::evolve_to(rest, grid, rules, seconds(0.0), seconds(12.0), model, run);
  const auto &record = path.trajectory.state();
  const auto end = gas::make(common::SeriesQuantity<gas::Density>::from_si(record.get<gas::Density>("density").si_value().select(0, -1)),
                             common::SeriesQuantity<gas::MomDensity>::from_si(record.get<gas::MomDensity>("momentum").si_value().select(0, -1)),
                             common::SeriesQuantity<gas::EnergyDensity>::from_si(record.get<gas::EnergyDensity>("energy").si_value().select(0, -1)), grid, model);
  const double rho = end.density().si_value().select(0, 50).item<double>(), u = gas::velocity(end, grid).si_value().select(0, 0).select(0, 50).item<double>();
  const double p = gas::pressure(end, grid, model).si_value().select(0, 50).item<double>(), T = gas::temperature(end, grid, model).si_value().select(0, 50).item<double>();

  // the isentropic relations give the steady state: p / p0 = (1 + (gamma-1) M^2 / 2)^(-gamma/(gamma-1)) and T / T0 = 1 / (1 + (gamma-1) M^2 / 2)
  const double mach = std::sqrt(2.0 / (gamma - 1.0) * (std::pow(total_pressure / exit_pressure, (gamma - 1.0) / gamma) - 1.0));
  const double t_exact = total_temperature / (1.0 + 0.5 * (gamma - 1.0) * mach * mach);
  out.writeln("mid-duct state at t = 12 after ", path.steps, " steps:   density ", rho, ", speed ", u, ", pressure ", p, ", temperature ", T);
  out.writeln("isentropic theory:                          density ", exit_pressure / t_exact, ", speed ", mach * std::sqrt(gamma * t_exact), ", pressure ", exit_pressure, ", temperature ", t_exact, "  (Mach ", mach, ")");
}
