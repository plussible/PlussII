#include <pluss/ma.h>
#include <pluss/tils/kit/output.h>

namespace sp = pluss::subsp::natsci::biology::spatial;
using namespace pluss::tils;

int main() {
  OutputEngine out;
  out.print_defaults(PrintOptions{}.sci(2));
  const std::int64_t n = 40;
  const double length = 2.0, pi = std::acos(-1.0), d = 0.5, t = 1.0;
  const auto g = sp::box({n}, {length});
  const double h = g.axes[0].spacing();
  const auto x = pluss::series::arange(0, n, 1, pluss::ScalarType::Float64).add(0.5).mul(h);
  const auto u0 = x.mul(pi / length).cos().unsqueeze(0);
  const double eigenvalue = -4.0 / (h * h) * std::pow(std::sin(0.5 * pi * h / length), 2);
  const auto u = sp::integrate(u0, pluss::make_series({d}), g, sp::Reaction{}, 0.0, t, 500);
  out.writeln("largest error against exp(D lambda t) u0 =", u.sub(u0.mul(std::exp(d * eigenvalue * t))).abs().amax().item<double>());
}
