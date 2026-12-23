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
static common::ScalarQuantity<common::Time> seconds(double v) { return common::ScalarQuantity<common::Time>::from_si(v); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(5).with_sep(""));
  gas::Model model;  // dimensionless gas, T = p / rho
  model.gas_constant = common::ScalarQuantity<gas::SpecificGasConstant>::from_si(1.0);

  // a shear wave in a periodic square of side 1: the cross-stream speed v = 0.01 sin(2 pi x) in a uniform gas of density 1 and pressure 1
  const std::int64_t n = 32, m = 4;
  const auto grid = spatial::make_periodic_grid({n, m}, {metres(1.0 / n), metres(1.0 / m)});
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).div(static_cast<double>(n)).reshape({n, 1}).expand({n, m}, true);
  const auto rho = pluss::series::ones({n, m}, pluss::ScalarType::Float64);
  const auto v = x.mul(2.0 * std::numbers::pi).sin().mul(0.01);
  const auto momentum = pluss::series::zeros_like(v).unsqueeze(0).unite(std::vector<pluss::Series>{v.unsqueeze(0)}, 0);  // [component, x, y]
  const auto energy = rho.div(0.4).add(v.square().mul(0.5));
  const auto state = gas::make(common::SeriesQuantity<gas::Density>::from_si(rho), common::SeriesQuantity<gas::MomDensity>::from_si(momentum),
                               common::SeriesQuantity<gas::EnergyDensity>::from_si(energy), grid, model);

  // the step limit has an acoustic part and a diffusive part; the smaller one rules
  out.writeln("shear viscosity   acoustic limit   diffusive limit   allowed step");
  for (double mu : {0.0, 0.002, 0.01, 0.05}) {
    gas::Transport transport;
    transport.shear = common::ScalarQuantity<gas::DynamicViscosity>::from_si(mu);
    const auto limits = gas::limits(state, grid, model, transport);
    out.writeln("  ", mu, "          ", limits.acoustic.si_value().item<double>(), "          ", limits.diffusion.si_value().item<double>(), "          ", limits.allowed.si_value().item<double>());
  }

}
