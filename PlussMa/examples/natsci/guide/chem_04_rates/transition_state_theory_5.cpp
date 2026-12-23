#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace chemistry = pluss::ma::natsci::chemistry;

namespace rate = chemistry::rate_theory;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static std::vector<double> flat(const pluss::Series &s) { return s.reshape({s.numel()}).items<double>(); }

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // an Eyring plot over a narrow temperature window cannot separate the enthalpy from the entropy of activation
  const auto run = [&](std::vector<double> temps) {
    const auto temperature = vec(temps);
    const auto dg = temperature.mul(-1.0).mul(-40.0).add(70000.0);
    const auto k = rate::eyring_rate(dg, temperature).mul(1.0 + 0.0);
    // 1 percent alternating scatter in the measured constants
    const auto noise = vec({1.01, 0.99, 1.01, 0.99, 1.01}).slice(0, 0, (int64_t)temps.size());
    const auto fit = rate::eyring_fit(temperature, k.mul(noise));
    out.writeln("window ", temps.front(), " to ", temps.back(), " K: enthalpy ", flat(fit.enthalpy.div(1000.0)), " +/- ", flat(fit.enthalpy_error.div(1000.0)), " kJ/mol, entropy ", flat(fit.entropy), " +/- ", flat(fit.entropy_error), " J/mol/K");
  };
  run({290.0, 300.0, 310.0, 320.0, 330.0});
  run({298.0, 299.0, 300.0, 301.0, 302.0});
}
