#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace pva = pluss::subsp::natsci::biology::population::count_pva;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  // 40 yearly censuses of a population whose log abundance has drift 0.01 and variance 0.02 per year, observed with error variance 0.01
  const std::int64_t n = 40;
  const auto change = pluss::series::randn({n}, pluss::ScalarType::Float64, 11).mul(std::sqrt(0.02)).add(0.01);
  const auto truth = change.cumsum(0, false).add(std::log(150.0));
  const auto noise = pluss::series::randn({n}, pluss::ScalarType::Float64, 12).mul(std::sqrt(0.01));
  const auto counts = truth.add(noise).exp();
  const auto f = pva::fit(counts);
  out.writeln("mu     =", f.parameters.mu, "+/-", f.mu_se, " true 0.01");
  out.writeln("sigma2 =", f.parameters.sigma2, "+/-", f.sigma2_se, " true 0.02");
  out.writeln("eta2   =", f.parameters.eta2, "+/-", f.eta2_se, " true 0.01");
  out.writeln("loglik =", f.loglik, " converged =", f.converged);
}
