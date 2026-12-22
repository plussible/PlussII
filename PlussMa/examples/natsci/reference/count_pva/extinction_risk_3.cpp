#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // 40 yearly censuses of a population whose log abundance has drift 0.01 and variance 0.02 per year, observed with error variance 0.01
  const std::int64_t n = 40;
  const auto change = pluss::series::randn({n}, pluss::ScalarType::Float64, 11).mul(std::sqrt(0.02)).add(0.01);
  const auto truth = change.cumsum(0, false).add(std::log(150.0));
  const auto noise = pluss::series::randn({n}, pluss::ScalarType::Float64, 12).mul(std::sqrt(0.01));
  const auto counts = truth.add(noise).exp();
  const auto f = pva::fit(counts);
  auto exact = f;
  exact.filtered_var = 0.0;  // treat the last count as the exact abundance
  const auto horizon = pluss::make_series({10.0, 50.0});
  const auto one = horizon.mul(0.0).add(1.0);
  const double distance = f.filtered_mean - std::log(50.0);
  out.writeln("uncertain current abundance =", pva::extinction_risk(f, 50.0, horizon).items<double>());
  out.writeln("exact current abundance     =", pva::extinction_risk(exact, 50.0, horizon).items<double>());
  out.writeln("quasi_extinction_cdf        =", pluss::subsp::natsci::biology::population::birth_death::quasi_extinction_cdf(one.mul(f.parameters.mu), one.mul(f.parameters.sigma2), one.mul(distance), horizon).items<double>());
  try {
    pva::extinction_risk(f, 0.0, horizon);
  } catch (const pluss::Error &e) {
    out.writeln(e.message());
  }
}
