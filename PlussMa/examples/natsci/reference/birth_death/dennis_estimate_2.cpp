#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace bd = pluss::subsp::natsci::biology::population::birth_death;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
  const auto drift = [](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(0.08); };
  const auto diffusion = [](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(0.2); };
  const auto x0 = pluss::series::full({20000}, std::log(100.0), pluss::ScalarType::Float64);
  const auto path = sg::simulate(drift, diffusion, x0, 10.0, 10, 4, 5);
  const auto counts = path.x.exp().transpose(0, 1);
  const auto e = bd::dennis_estimate(counts, pluss::series::arange(0.0, 11.0, 1.0, pluss::ScalarType::Float64));
  out.writeln("mean mu     =", e.mu.mean().item<double>(), " true 0.08");
  out.writeln("mean sigma2 =", e.sigma2.mean().item<double>(), " true 0.04");
  out.writeln("typical standard error of mu =", e.mu_standard_error.mean().item<double>());
}
