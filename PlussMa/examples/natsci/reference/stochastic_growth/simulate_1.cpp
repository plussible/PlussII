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
  const auto last = path.x.select(0, 4);
  out.writeln("shape =", path.x.sizes(), " block_time =", path.block_time);
  out.writeln("mean of ln N =", last.mean().item<double>(), " theory", std::log(10.0) + sg::stochastic_growth_rate(r, s) * horizon);
  out.writeln("sd of ln N   =", last.std().item<double>(), " theory", s * std::sqrt(horizon));
}
