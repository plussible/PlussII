#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(6));
  // 40 yearly censuses of a population whose log abundance has drift 0.01 and variance 0.02 per year, observed with error variance 1e-12
  const std::int64_t n = 40;
  const auto change = pluss::series::randn({n}, pluss::ScalarType::Float64, 11).mul(std::sqrt(0.02)).add(0.01);
  const auto truth = change.cumsum(0, false).add(std::log(150.0));
  const auto noise = pluss::series::randn({n}, pluss::ScalarType::Float64, 12).mul(std::sqrt(1e-12));
  const auto counts = truth.add(noise).exp();
  const auto f = pva::fit(counts);
  // the best model without observation error: the regression estimates with variance divisor q
  const auto log_change = counts.log().diff(1);
  const double mu = log_change.mean().item<double>(), sigma2 = log_change.sub(mu).square().mean().item<double>();
  out.writeln("fit                   : mu =", f.parameters.mu, " sigma2 =", f.parameters.sigma2, " eta2 =", f.parameters.eta2, " loglik =", f.loglik);
  out.writeln("no observation error  : mu =", mu, " sigma2 =", sigma2, " eta2 = 0", " loglik =", pva::loglik(counts, {.mu = mu, .sigma2 = sigma2, .eta2 = 0.0}));
}
