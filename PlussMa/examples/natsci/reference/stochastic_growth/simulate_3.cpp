#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sg = pluss::subsp::natsci::biology::population::stochastic_growth;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const double r = 0.4, s = 0.5, horizon = 2.0;
  const auto drift = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(r - 0.5 * s * s); };
  const auto diffusion = [&](double, const pluss::Series &x, const pluss::Series &) { return x.mul(0.0).add(s); };
  const auto x0 = pluss::series::full({20000}, std::log(10.0), pluss::ScalarType::Float64);
  const auto a = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 3).x;
  const auto b = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 3).x;
  const auto c = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 4).x;
  const auto m = sg::simulate(drift, diffusion, x0, horizon, 4, 8, 3, pluss::subsp::math::sde::SdeMethod::Milstein).x;
  out.writeln("same seed, max difference      =", a.sub(b).abs().amax().item<double>());
  out.writeln("other seed, max difference     =", a.sub(c).abs().amax().item<double>());
  out.writeln("Milstein, max difference       =", a.sub(m).abs().amax().item<double>());
}
