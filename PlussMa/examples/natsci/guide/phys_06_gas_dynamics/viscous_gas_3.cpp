#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

#include <cmath>
#include <numbers>

using namespace pluss::tils;
namespace natsci = pluss::ma::natsci;
namespace common = natsci::common;
namespace spatial = common::spatial;
namespace gas = natsci::physics::fluids::gas;

static common::ScalarQuantity<common::Length> metres(double v) { return common::ScalarQuantity<common::Length>::from_si(v); }

// air at pressure p and temperature T, flowing at speed (u, v) in a periodic n x n square of side 1 metre
static gas::State air(const spatial::PeriodicGrid &grid, std::int64_t n, const pluss::Series &T, const pluss::Series &u, double p) {
  const gas::Model model;  // the defaults are air: gamma 1.4 and R = 287.05 J/(kg K)
  const auto rho = pluss::series::full_like(T, p).div(T.mul(model.gas_constant.si_value()));
  const auto momentum = rho.mul(u).unsqueeze(0).unite(std::vector<pluss::Series>{pluss::series::zeros_like(u).unsqueeze(0)}, 0);
  const auto energy = pluss::series::full_like(T, p / 0.4).add(rho.mul(u.square()).mul(0.5));
  return gas::make(common::SeriesQuantity<gas::Density>::from_si(rho), common::SeriesQuantity<gas::MomDensity>::from_si(momentum),
                   common::SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid);
}

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(4).with_sep(""));
  const std::int64_t n = 16;
  const auto grid = spatial::make_periodic_grid({n, n}, {metres(1.0 / n), metres(1.0 / n)});
  const gas::Model model;
  const gas::SutherlandLaw law;  // the defaults are air: mu = 1.716e-5 Pa s at 273.15 K, S = 110.4 K, Pr = 0.71
  const auto zero = pluss::series::zeros({n, n}, pluss::ScalarType::Float64);

  out.writeln("Sutherland's law for air at 101325 Pa: temperature, viscosity from the library, viscosity from the formula, conductivity");
  for (double T : {250.0, 300.0, 400.0, 800.0}) {
    const auto state = air(grid, n, pluss::series::full({n, n}, T, pluss::ScalarType::Float64), zero, 101325.0);
    const auto field = gas::transport(state, grid, model, law);
    const double mu = field.shear.si_value().select(0, 3).select(0, 3).item<double>();
    const double formula = 1.716e-5 * std::pow(T / 273.15, 1.5) * (273.15 + 110.4) / (T + 110.4);
    const double k = field.heat.si_value().select(0, 3).select(0, 3).item<double>();
    out.writeln("  ", T, " K  ", mu, "  ", formula, "  ", k, " W/(m K)");
  }

  // a shear flow u = 20 sin(2 pi y) m/s at 300 K: the shear stress is mu du/dy, largest where the flow is steepest
  const auto y = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).div(static_cast<double>(n)).reshape({1, n}).expand({n, n}, true);
  const auto u = y.mul(2.0 * std::numbers::pi).sin().mul(20.0);
  const auto state = air(grid, n, pluss::series::full({n, n}, 300.0, pluss::ScalarType::Float64), u, 101325.0);
  const auto mu = gas::transport(state, grid, model, law).shear.si_value().select(0, 0).select(0, 0).item<double>();
  const auto tau = gas::stress(state, grid, gas::Transport{common::ScalarQuantity<gas::DynamicViscosity>::from_si(mu), common::ScalarQuantity<gas::DynamicViscosity>::from_si(0.0),
                                                           common::ScalarQuantity<gas::ThermalConductivity>::from_si(0.0)})
                       .si_value();
  out.writeln("stress tensor has shape ", tau.sizes());
  out.writeln("largest shear stress ", tau.abs().max().item<double>(), " Pa; the exact peak mu * 20 * 2 pi = ", mu * 20.0 * 2.0 * std::numbers::pi, " Pa");
  // the grid samples the wave at cell centres and differences it across two cells: that gives mu * 20 * cos(k y) * sin(k h) / h at the cell nearest the peak
  const double h = 1.0 / n, k = 2.0 * std::numbers::pi;
  out.writeln("what a central difference on this grid gives at the cell nearest the peak: ", mu * 20.0 * std::cos(k * 0.5 * h) * std::sin(k * h) / h, " Pa");
}
