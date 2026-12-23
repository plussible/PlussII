#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

using namespace pluss::tils;
namespace biology = pluss::ma::natsci::biology;
namespace population = biology::population;
namespace dynamics = biology::dynamics;
static pluss::Series vec(std::vector<double> v) { return pluss::series::make(v).to(pluss::ScalarType::Float64); }
static pluss::Series mat(std::initializer_list<std::initializer_list<double>> m) { return pluss::series::make(m).to(pluss::ScalarType::Float64); }

namespace birth_death = population::birth_death;
int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4).with_sep(""));
  // ten yearly counts of a population; the diffusion estimates of its drift and variability come from the log ratios
  const auto counts = vec({200.0, 214.0, 196.0, 230.0, 247.0, 221.0, 256.0, 268.0, 249.0, 281.0});
  const auto years = vec({0.0, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0});
  const auto fit = birth_death::dennis_estimate(counts, years);
  out.writeln("drift mu          = ", fit.mu, " (standard error ", fit.mu_standard_error, ")");
  out.writeln("variance sigma^2  = ", fit.sigma2);
  // risk that the population falls to 100 within 20 and 50 years
  const auto xd = vec({std::log(281.0 / 100.0), std::log(281.0 / 100.0)});
  out.writeln("risk of falling below 100 in 20 and 50 years = ", birth_death::quasi_extinction_cdf(vec({(fit.mu).reshape({-1}).select(0, 0).item<double>(), (fit.mu).reshape({-1}).select(0, 0).item<double>()}), vec({(fit.sigma2).reshape({-1}).select(0, 0).item<double>(), (fit.sigma2).reshape({-1}).select(0, 0).item<double>()}), xd, vec({20.0, 50.0})));
}
