#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.fixed(4));
  const double r = 0.4, s = 0.5, horizon = 2.0;
  const auto drift = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(r - 0.5 * s * s); };
  const auto diffusion = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(s); };
  const auto x0 = pluss::series::full({20000}, std::log(10.0), pluss::ScalarType::Float64);
  const auto path = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 3);
  const double barrier = std::log(2.0);
  const auto p = sg::crossing_probability(path.x, barrier, s, path.block_time);
  const double mu = r - 0.5 * s * s, d = std::log(10.0) - barrier;
  const auto phi = [](const pluss::Series &z) { return z.mul(1.0 / std::sqrt(2.0)).erf().add(1.0).mul(0.5); };
  const auto z1 = pluss::make_series({(-d - mu * horizon) / (s * std::sqrt(horizon))});
  const auto z2 = pluss::make_series({(-d + mu * horizon) / (s * std::sqrt(horizon))});
  out.writeln("bridge-corrected estimate =", p.mean().item<double>());
  out.writeln("exact first passage       =", phi(z1).add(phi(z2).mul(std::exp(-2.0 * mu * d / (s * s)))).items<double>());
}
